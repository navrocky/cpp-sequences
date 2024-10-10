#include "signer.h"

#include <vector>

#include <cpcsp/CSP_WinCrypt.h>
#include <cpcsp/CSP_WinDef.h>
#include <cpcsp/WinCryptEx.h>

#include <lib/core/finalize.h>
#include <lib/core/wrapper.h>

#include "mutex.h"
#include "tools.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

namespace {

Data getCryptFuncResultData(
    const std::function<bool(BYTE* pbData, DWORD* pdwDataLen)>& func, const QString& errorMessage)
{
    DWORD dataLen = 0;
    if (!func(nullptr, &dataLen))
        throw CPCSPException(errorMessage);
    Data res(dataLen, 0);

    static_assert(sizeof(BYTE) == sizeof(char));

    if (!func((BYTE*)res.data(), &dataLen))
        throw CPCSPException(errorMessage);
    return res;
}

template <typename T>
T getCryptFuncNumericResult(
    const std::function<bool(BYTE* pbData, DWORD* pdwDataLen)>& func, const QString& errorMessage)
{
    DWORD dataLen = 0;
    if (!func(nullptr, &dataLen))
        throw CPCSPException(errorMessage);
    if (sizeof(T) != dataLen)
        throw Core::InternalErrorException(QString("<ab05a0f0> Wrong data size: %1").arg(errorMessage));
    T res = 0;
    if (!func((BYTE*)&res, &dataLen))
        throw CPCSPException(errorMessage);
    return res;
}

Wrapper<HCRYPTHASH> calcHash(HCRYPTPROV hProv, ALG_ID algId, const Data& data)
{
    HCRYPTHASH hHash;
    if (!CryptCreateHash(hProv, algId, 0, 0, &hHash))
        throw CPCSPException("<9763137a> Error during CryptCreateHash");

    auto wrapped = wrap(hHash, [](const auto& h) { CryptDestroyHash(h); });

    if (!CryptHashData(hHash, (const BYTE*)(data.data()), data.size(), 0))
        throw CPCSPException("<d14294e9> Error during CryptHashData");

    return wrapped;
}

QString getSignatureAlgorithm(HCRYPTPROV prov, DWORD keySpec)
{
    HCRYPTKEY hKey;
    if (!CryptGetUserKey(prov, keySpec, &hKey))
        throw CPCSPException("<a4be2cc5>");
    finalize { CryptDestroyKey(hKey); };

    auto certBody = getCryptFuncResultData(
        [&](auto data, auto dataLen) { return CryptGetKeyParam(hKey, KP_CERTIFICATE, data, dataLen, 0); },
        "<08a68c9c>");

    PCCERT_CONTEXT certCtx = CertCreateCertificateContext(Encoding, (BYTE*)certBody.data(), certBody.size());
    finalize
    {
        if (!CertFreeCertificateContext(certCtx))
            throw CPCSPException("<93f3a170>");
    };
    return certCtx->pCertInfo->SignatureAlgorithm.pszObjId;
}

ALG_ID getHashAlgForSignAlg(const QString& alg)
{
    if (alg == szOID_CP_GOST_R3411_12_256_R3410)
        return CALG_GR3411_2012_256;
    if (alg == szOID_CP_GOST_R3411_12_512_R3410)
        return CALG_GR3411_2012_512;
    if (alg == szOID_RSA_SHA256RSA)
        return CALG_SHA_256;
    if (alg == szOID_RSA_SHA384RSA)
        return CALG_SHA_384;
    if (alg == szOID_RSA_SHA512RSA)
        return CALG_SHA_512;
    throw Core::Exception(
        Core::StdError::IllegalArgument, QString("<547be1c4> Unsupported signature algorithm: %1").arg(alg));
}

}

Signer::Signer(const Opts& opts)
    : opts(opts)
{
}

Wrapper<HCRYPTKEY> importPublicKey(HCRYPTPROV hProv, PCCERT_CONTEXT cert)
{
    HCRYPTKEY hKey;
    if (!CryptImportPublicKeyInfo(hProv, Encoding, &cert->pCertInfo->SubjectPublicKeyInfo, &hKey))
        throw CPCSPException("<91ff23a9> Cannot import public key");
    return wrap(hKey, [](auto h) {
        if (!CryptDestroyKey(h))
            throw CPCSPException("<8a4791cc>");
    });
}

Data Signer::sign(const ContextPtr& ctx, const Data& data, const QString& certAlias, const SignOpts& signOpts) const
{
    return handleCSPErrorAndResetCache(opts.cryptoContextProvider, certAlias, [&]() {
        auto lock = opts.m->getLock();
        auto prov = opts.cryptoContextProvider->createByName(ctx, certAlias);

        auto hashAlgId = getHashAlgForSignAlg(getSignatureAlgorithm((*prov).hProv, (*prov).keySpec));
        auto hash = calcHash(prov->hProv, hashAlgId, data);

        auto signature = getCryptFuncResultData(
            [&](auto data, auto dataLen) { return CryptSignHash(*hash, prov->keySpec, nullptr, 0, data, dataLen); },
            "<b0ec6c5b> CryptSignHash");

        if (signOpts.reverseSignature)
            std::reverse(signature.begin(), signature.end());

        return signature;
    });
}

Data Signer::signHash(
    const ContextPtr& ctx, const Data& hashData, const QString& certAlias, const SignHashOpts& signHashOpts) const
{
    return handleCSPErrorAndResetCache(opts.cryptoContextProvider, certAlias, [&]() {
        auto lock = opts.m->getLock();
        auto prov = opts.cryptoContextProvider->createByName(ctx, certAlias);

        auto hashAlgId = getHashAlgForSignAlg(getSignatureAlgorithm((*prov).hProv, (*prov).keySpec));

        HCRYPTHASH hHash;
        if (!CryptCreateHash(prov->hProv, hashAlgId, 0, 0, &hHash))
            throw CPCSPException("<9763137a> Error during CryptCreateHash");
        finalize { CryptDestroyHash(hHash); };

        auto hashSizeData = getCryptFuncNumericResult<uint32_t>(
            [&](auto data, auto dataLen) { return CryptGetHashParam(hHash, HP_HASHSIZE, data, dataLen, 0); },
            "<6da6cf0b> CryptGetHashParam");
        if (hashData.size() != hashSizeData)
            throw Core::IllegalArgumentException(
                QString("<22c9af40> Invalid hash size. Expected %1 bytes").arg(hashSizeData));

        if (!CryptSetHashParam(hHash, HP_HASHVAL, (BYTE*)hashData.data(), 0))
            throw CPCSPException("<71e5896c> CryptSetHashParam");

        auto signature = getCryptFuncResultData(
            [&](auto data, auto dataLen) { return CryptSignHash(hHash, prov->keySpec, nullptr, 0, data, dataLen); },
            "<b0ec6c5b> CryptSignHash");

        if (signHashOpts.reverseSignature)
            std::reverse(signature.begin(), signature.end());

        return signature;
    });
}

bool verifyImpl(const Data& data, const Data& signature, HCRYPTPROV prov, HCRYPTKEY pubKey, const QString& pubKeyAlg,
    const VerifyOpts& verifyOpts)
{
    auto hashAlgId = getHashAlgForSignAlg(pubKeyAlg);
    auto hash = calcHash(prov, hashAlgId, data);

    auto reversed = signature;
    if (verifyOpts.reverseSignature)
        std::reverse(reversed.begin(), reversed.end());

    if (!CryptVerifySignature(*hash, (const BYTE*)reversed.data(), reversed.size(), pubKey, nullptr, 0)) {
        if (GetLastError() == (DWORD)NTE_BAD_SIGNATURE)
            return false;
        throw CPCSPException("<a3880c27> Cannot verify signature");
    }
    return true;
}

bool Signer::verify(const ContextPtr& ctx, const Data& data, const Data& signature, const QString& certAlias,
    const VerifyOpts& verifyOpts) const
{
    return handleCSPErrorAndResetCache(opts.cryptoContextProvider, certAlias, [&]() {
        auto lock = opts.m->getLock();
        Wrapper<ProviderInfo> prov;
        Wrapper<HCRYPTKEY> pubKey;
        QString pubKeyAlg;

        auto cert = loadCertFromStore(opts.config, certAlias);
        if (cert.isNotEmpty()) {
            prov = opts.cryptoContextProvider->createEmpty();
            pubKey = importPublicKey((*prov).hProv, *cert);
            pubKeyAlg = (*cert)->pCertInfo->SignatureAlgorithm.pszObjId;
        } else {
            prov = opts.cryptoContextProvider->createByName(ctx, certAlias);
            HCRYPTKEY hKey;
            if (!CryptGetUserKey((*prov).hProv, (*prov).keySpec, &hKey))
                throw CPCSPException("<0eb19c9e> Cannot get public key");
            pubKey = wrap(hKey, [](auto h) {
                if (!CryptDestroyKey(h))
                    throw CPCSPException("<3a771a7e>");
            });
            pubKeyAlg = getSignatureAlgorithm((*prov).hProv, (*prov).keySpec);
        }

        return verifyImpl(data, signature, (*prov).hProv, *pubKey, pubKeyAlg, verifyOpts);
    });
}

bool Signer::verify(const ContextPtr& ctx, const Data& data, const Data& signature, const Data& cert,
    const VerifyOpts& verifyOpts) const
{
    auto lock = opts.m->getLock();
    auto prov = opts.cryptoContextProvider->createEmpty();

    auto certCtx = CertCreateCertificateContext(Encoding, (const BYTE*)cert.data(), cert.size());
    finalize
    {
        if (!CertFreeCertificateContext(certCtx))
            throw CPCSPException("<3b75902e>");
    };

    auto pubKey = importPublicKey((*prov).hProv, certCtx);
    auto pubKeyAlg = certCtx->pCertInfo->SignatureAlgorithm.pszObjId;

    return verifyImpl(data, signature, (*prov).hProv, *pubKey, pubKeyAlg, verifyOpts);
}

}
}
}

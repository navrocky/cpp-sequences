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

    DWORD certSize;

    if (!CryptGetKeyParam(hKey, KP_CERTIFICATE, nullptr, &certSize, 0))
        throw CPCSPException("<08a68c9c>");

    std::vector<BYTE> certBody(certSize);

    if (!CryptGetKeyParam(hKey, KP_CERTIFICATE, certBody.data(), &certSize, 0))
        throw CPCSPException("<91e001a9>");

    PCCERT_CONTEXT certCtx = CertCreateCertificateContext(Encoding, certBody.data(), certSize);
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

Data Signer::sign(const ContextPtr& ctx, const Data& data, const QString& certAlias) const
{
    return handleCSPErrorAndResetCache(opts.cryptoContextProvider, certAlias, [&]() {
        auto lock = opts.m->getLock();
        auto prov = opts.cryptoContextProvider->createByName(ctx, certAlias);

        auto hashAlgId = getHashAlgForSignAlg(getSignatureAlgorithm((*prov).hProv, (*prov).keySpec));
        auto hash = calcHash((*prov).hProv, hashAlgId, data);

        DWORD dwSigLen = 0;
        if (!CryptSignHash(*hash, (*prov).keySpec, nullptr, 0, nullptr, &dwSigLen))
            throw CPCSPException("<b0ec6c5b> Error during CryptSignHash");

        Data signature(dwSigLen, 0);

        if (!CryptSignHash(*hash, (*prov).keySpec, nullptr, 0, (BYTE*)signature.data(), &dwSigLen))
            throw CPCSPException("<212ea350> Error during CryptSignHash");

        std::reverse(signature.begin(), signature.end());

        return signature;
    });
}

bool verifyImpl(const Data& data, const Data& signature, HCRYPTPROV prov, HCRYPTKEY pubKey, const QString& pubKeyAlg)
{
    auto hashAlgId = getHashAlgForSignAlg(pubKeyAlg);
    auto hash = calcHash(prov, hashAlgId, data);

    auto reversed = signature;
    std::reverse(reversed.begin(), reversed.end());

    if (!CryptVerifySignature(*hash, (const BYTE*)reversed.data(), reversed.size(), pubKey, nullptr, 0)) {
        if (GetLastError() == (DWORD)NTE_BAD_SIGNATURE)
            return false;
        throw CPCSPException("<a3880c27> Cannot verify signature");
    }
    return true;
}

bool Signer::verify(const ContextPtr& ctx, const Data& data, const Data& signature, const QString& certAlias) const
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

        return verifyImpl(data, signature, (*prov).hProv, *pubKey, pubKeyAlg);
    });
}

bool Signer::verify(const ContextPtr& ctx, const Data& data, const Data& signature, const Data& cert) const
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

    return verifyImpl(data, signature, (*prov).hProv, *pubKey, pubKeyAlg);
}

}
}
}

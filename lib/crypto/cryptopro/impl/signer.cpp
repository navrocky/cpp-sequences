#include "signer.h"

#include <stdexcept>
#include <vector>

#include <cpcsp/CSP_WinDef.h>
#include <cpcsp/WinCryptEx.h>

#include <lib/core/finalize.h>
#include <lib/core/wrapper.h>

#include "tools.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

namespace {

QString getContainerName(const QString& keyStore, const QString& certAlias)
{
    return QString("\\\\.\\%1\\%2").arg(keyStore, certAlias);
}

Wrapper<HCRYPTPROV> createContext(DWORD provType, const ConfigPtr& config, const QString& certAlias)
{
    HCRYPTPROV hProv;
    auto name = getContainerName(config->keyStore, certAlias).toUtf8();

    if (!CryptAcquireContext(&hProv, name.data(), nullptr, provType, 0))
        throw CPCSPException("<84a00695> Cannot acquire context");

    auto wrapped = wrap(hProv, [](const auto& h) { CryptReleaseContext(h, 0); });

    auto key = config->getKey(certAlias);
    if (key) {
        auto pin = key->pin.toUtf8();
        CryptSetProvParam(hProv, PP_SIGNATURE_PIN, (const BYTE*)pin.data(), 0);
    }

    return wrapped;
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

QString getAlgorithmOfPubKey(HCRYPTPROV ctx)
{
    DWORD pubKeyInfoSize;
    if (!CryptExportPublicKeyInfo(ctx, AT_SIGNATURE, X509_ASN_ENCODING | PKCS_7_ASN_ENCODING, nullptr, &pubKeyInfoSize))
        throw CPCSPException("<b081ffd8>");
    auto pubKeyInfo = (PCERT_PUBLIC_KEY_INFO)malloc(pubKeyInfoSize);
    if (!pubKeyInfo)
        throw std::bad_alloc();
    finalize { free(pubKeyInfo); };
    if (!CryptExportPublicKeyInfo(
            ctx, AT_SIGNATURE, X509_ASN_ENCODING | PKCS_7_ASN_ENCODING, pubKeyInfo, &pubKeyInfoSize))
        throw CPCSPException("<6dd39052>");
    return QString::fromLatin1(pubKeyInfo->Algorithm.pszObjId);
}

#define szOID_RSA_SHA256RSA "1.2.840.113549.1.1.1"

ALG_ID getHashAlgForKeyAlg(const QString& pubKeyAlg)
{
    if (pubKeyAlg == szOID_CP_GOST_R3410_12_256)
        return CALG_GR3411_2012_256;
    if (pubKeyAlg == szOID_CP_GOST_R3410_12_512)
        return CALG_GR3411_2012_512;
    if (pubKeyAlg == szOID_RSA_SHA256RSA)
        return CALG_SHA;
    throw Core::Exception(QString("<5f2cf842> Unsupported public key algorithm: %1").arg(pubKeyAlg));
}

}

Signer::Signer(const ConfigPtr& config)
    : config(config)
{
}

Data Signer::sign(const Data& data, const QString& certAlias) const
{
    // By now provType seems to be ignored by CryptoPro, so for example we can open a container with GOST_2012_256 keys
    // by PROV_RSA_AES provider
    auto ctx = createContext(PROV_GOST_2012_256, config, certAlias);

    auto hashAlgId = getHashAlgForKeyAlg(getAlgorithmOfPubKey(*ctx));
    auto hash = calcHash(*ctx, hashAlgId, data);

    DWORD dwSigLen = 0;
    if (!CryptSignHash(*hash, AT_SIGNATURE, nullptr, 0, nullptr, &dwSigLen))
        throw CPCSPException("<b0ec6c5b> Error during CryptSignHash");

    Data signature(dwSigLen, 0);

    if (!CryptSignHash(*hash, AT_SIGNATURE, nullptr, 0, (BYTE*)signature.data(), &dwSigLen))
        throw CPCSPException("<212ea350> Error during CryptSignHash");

    return signature;
}

bool Signer::verify(const Data& data, const Data& signature, const QString& certAlias) const
{
    // By now provType seems to be ignored by CryptoPro, so for example we can open a container with GOST_2012_256 keys
    // by PROV_RSA_AES provider
    auto ctx = createContext(PROV_GOST_2012_256, config, certAlias);

    auto hashAlgId = getHashAlgForKeyAlg(getAlgorithmOfPubKey(*ctx));
    auto hash = calcHash(*ctx, hashAlgId, data);

    HCRYPTKEY hPubKey;
    if (!CryptGetUserKey(*ctx, AT_SIGNATURE, &hPubKey))
        throw CPCSPException("<0eb19c9e> Cannot get public key");
    finalize { CryptDestroyKey(hPubKey); };

    if (!CryptVerifySignature(*hash, (const BYTE*)signature.data(), signature.size(), hPubKey, nullptr, 0)) {
        if (GetLastError() == (DWORD)NTE_BAD_SIGNATURE)
            return false;
        throw CPCSPException("<a3880c27> Cannot verify signature");
    }
    return true;
}

}
}
}

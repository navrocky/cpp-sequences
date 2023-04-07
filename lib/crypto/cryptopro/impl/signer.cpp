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

Wrapper<HCRYPTHASH> calcHash(HCRYPTPROV hProv, ALG_ID algId, const Data& data)
{
    HCRYPTHASH hHash;
    if (!CryptCreateHash(hProv, algId, 0, 0, &hHash))
        throw CPCSPException(Core::StdError::InternalError, "<9763137a> Error during CryptCreateHash");

    auto wrapped = wrap(hHash, [](const auto& h) { CryptDestroyHash(h); });

    if (!CryptHashData(hHash, (const BYTE*)(data.data()), data.size(), 0))
        throw CPCSPException(Core::StdError::InternalError, "<d14294e9> Error during CryptHashData");

    return wrapped;
}

QString getAlgorithmOfPubKey(HCRYPTPROV ctx)
{
    DWORD pubKeyInfoSize;
    if (!CryptExportPublicKeyInfo(ctx, AT_SIGNATURE, X509_ASN_ENCODING | PKCS_7_ASN_ENCODING, nullptr, &pubKeyInfoSize))
        throw CPCSPException(Core::StdError::InternalError, "<b081ffd8>");
    auto pubKeyInfo = (PCERT_PUBLIC_KEY_INFO)malloc(pubKeyInfoSize);
    if (!pubKeyInfo)
        throw std::bad_alloc();
    finalize { free(pubKeyInfo); };
    if (!CryptExportPublicKeyInfo(
            ctx, AT_SIGNATURE, X509_ASN_ENCODING | PKCS_7_ASN_ENCODING, pubKeyInfo, &pubKeyInfoSize))
        throw CPCSPException(Core::StdError::InternalError, "<6dd39052>");
    return QString::fromLatin1(pubKeyInfo->Algorithm.pszObjId);
}

ALG_ID getHashAlgForKeyAlg(const QString& pubKeyAlg)
{
    if (pubKeyAlg == szOID_CP_GOST_R3410_12_256)
        return CALG_GR3411_2012_256;
    if (pubKeyAlg == szOID_CP_GOST_R3410_12_512)
        return CALG_GR3411_2012_512;
    if (pubKeyAlg == szOID_RSA_RSA)
        return CALG_SHA;
    throw Core::Exception(
        Core::StdError::IllegalArgument, QString("<5f2cf842> Unsupported public key algorithm: %1").arg(pubKeyAlg));
}

}

Signer::Signer(const ConfigPtr& config)
    : config(config)
{
}

Data Signer::sign(const Data& data, const QString& certAlias) const
{
    auto ctx = createContext(config, certAlias);
    auto hashAlgId = getHashAlgForKeyAlg(getAlgorithmOfPubKey(*ctx));
    auto hash = calcHash(*ctx, hashAlgId, data);

    DWORD dwSigLen = 0;
    if (!CryptSignHash(*hash, AT_SIGNATURE, nullptr, 0, nullptr, &dwSigLen))
        throw CPCSPException(Core::StdError::InternalError, "<b0ec6c5b> Error during CryptSignHash");

    Data signature(dwSigLen, 0);

    if (!CryptSignHash(*hash, AT_SIGNATURE, nullptr, 0, (BYTE*)signature.data(), &dwSigLen))
        throw CPCSPException(Core::StdError::InternalError, "<212ea350> Error during CryptSignHash");

    return signature;
}

bool Signer::verify(const Data& data, const Data& signature, const QString& certAlias) const
{
    auto ctx = createContext(config, certAlias);

    auto hashAlgId = getHashAlgForKeyAlg(getAlgorithmOfPubKey(*ctx));
    auto hash = calcHash(*ctx, hashAlgId, data);

    HCRYPTKEY hPubKey;
    if (!CryptGetUserKey(*ctx, AT_SIGNATURE, &hPubKey))
        throw CPCSPException(Core::StdError::InternalError, "<0eb19c9e> Cannot get public key");
    finalize { CryptDestroyKey(hPubKey); };

    if (!CryptVerifySignature(*hash, (const BYTE*)signature.data(), signature.size(), hPubKey, nullptr, 0)) {
        if (GetLastError() == (DWORD)NTE_BAD_SIGNATURE)
            return false;
        throw CPCSPException(Core::StdError::InternalError, "<a3880c27> Cannot verify signature");
    }
    return true;
}

}
}
}

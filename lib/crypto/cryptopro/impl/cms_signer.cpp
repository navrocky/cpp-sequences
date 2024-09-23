#include "cms_signer.h"

#include <cpcsp/WinCryptEx.h>

#include <lib/core/exception.h>
#include <lib/core/finalize.h>
#include <lib/core/wrapper.h>

#include "mutex.h"
#include "tools.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

namespace {

const char* getHashOidByKeyOid(const char* keyOid)
{
    if (strcmp(keyOid, szOID_CP_GOST_R3410EL) == 0)
        return szOID_CP_GOST_R3411;
    if (strcmp(keyOid, szOID_CP_GOST_R3410_12_256) == 0)
        return szOID_CP_GOST_R3411_12_256;
    if (strcmp(keyOid, szOID_CP_GOST_R3410_12_512) == 0)
        return szOID_CP_GOST_R3411_12_512;
    if (strcmp(keyOid, szOID_RSA_RSA) == 0)
        return "2.16.840.1.101.3.4.2.1";
    throw Core::Exception(
        Core::StdError::IllegalArgument, QString("<89cd0fe4> Unsupported key algorithm: %1").arg(keyOid));
}

Wrapper<PCCERT_CONTEXT> createCertContext(
    const ContextPtr& ctx, const CryptoContextProviderPtr& cryptoContextProvider, const QString& certAlias)
{
    auto prov = cryptoContextProvider->createByName(ctx, certAlias);
    HCRYPTKEY hKey;
    if (!CryptGetUserKey((*prov).hProv, (*prov).keySpec, &hKey))
        throw CPCSPException("<f9b86ae1>");
    finalize { CryptDestroyKey(hKey); };

    DWORD certSize;

    if (!CryptGetKeyParam(hKey, KP_CERTIFICATE, nullptr, &certSize, 0))
        throw CPCSPException("<ba0d8105>");

    std::vector<BYTE> cert(certSize);

    if (!CryptGetKeyParam(hKey, KP_CERTIFICATE, cert.data(), &certSize, 0))
        throw CPCSPException("<6486679d>");

    auto certCtxPtr = CertCreateCertificateContext(PKCS_7_ASN_ENCODING | X509_ASN_ENCODING, cert.data(), certSize);
    if (!certCtxPtr)
        throw CPCSPException("<303380c9>");

    auto certCtx = wrap(certCtxPtr, [prov](auto ctx) { CertFreeCertificateContext(ctx); });

    CERT_KEY_CONTEXT privateKeyInfo;
    memset(&privateKeyInfo, 0, sizeof(CERT_KEY_CONTEXT));
    privateKeyInfo.cbSize = sizeof(privateKeyInfo);
    privateKeyInfo.hCryptProv = (*prov).hProv;
    privateKeyInfo.dwKeySpec = (*prov).keySpec;
    if (!CertSetCertificateContextProperty(
            *certCtx, CERT_KEY_CONTEXT_PROP_ID, CERT_STORE_NO_CRYPT_RELEASE_FLAG, &privateKeyInfo))
        throw CPCSPException("<aaecd557>");

    return certCtx;
}

}

CMSSigner::CMSSigner(const Opts& opts)
    : opts(opts)
{
}

Data CMSSigner::sign(const ContextPtr& ctx, const Data& data, const QString& certAlias) const
{
    return handleCSPErrorAndResetCache(opts.cryptoContextProvider, certAlias, [&]() {
        auto lock = opts.m->getLock();
        auto certCtx = createCertContext(ctx, opts.cryptoContextProvider, certAlias);

        PCCERT_CONTEXT pCertCtx = *certCtx;

        CRYPT_SIGN_MESSAGE_PARA stSignMessagePara;
        ZeroMemory(&stSignMessagePara, sizeof(CRYPT_SIGN_MESSAGE_PARA));
        stSignMessagePara.cbSize = sizeof(CRYPT_SIGN_MESSAGE_PARA);
        stSignMessagePara.dwMsgEncodingType = X509_ASN_ENCODING | PKCS_7_ASN_ENCODING;

        stSignMessagePara.pSigningCert = *certCtx;
        stSignMessagePara.HashAlgorithm.pszObjId
            = (char*)getHashOidByKeyOid(pCertCtx->pCertInfo->SubjectPublicKeyInfo.Algorithm.pszObjId);
        stSignMessagePara.rgpMsgCert = &pCertCtx;
        stSignMessagePara.cMsgCert = 1;

        DWORD MessageSizeArray[1];
        const BYTE* MessageArray[1];
        MessageSizeArray[0] = data.size();
        MessageArray[0] = (const BYTE*)data.constData();

        DWORD signatureSize;

        if (!CryptSignMessage(&stSignMessagePara, true, 1, MessageArray, MessageSizeArray, nullptr, &signatureSize))
            throw CPCSPException("<ae8ff695> Cannot get signature size");

        Data signature(signatureSize, 0);
        if (!CryptSignMessage(
                &stSignMessagePara, true, 1, MessageArray, MessageSizeArray, (BYTE*)signature.data(), &signatureSize))
            throw CPCSPException("<89c6f8cb> Cannot sign");

        return signature;
    });
}

bool CMSSigner::verify(const ContextPtr& ctx, const Data& data, const Data& signature, const QString& certAlias) const
{
    return handleCSPErrorAndResetCache(opts.cryptoContextProvider, certAlias, [&]() {
        auto lock = opts.m->getLock();
        CRYPT_VERIFY_MESSAGE_PARA stVerifyMessagePara;
        ZeroMemory(&stVerifyMessagePara, sizeof(CRYPT_VERIFY_MESSAGE_PARA));
        stVerifyMessagePara.cbSize = sizeof(CRYPT_VERIFY_MESSAGE_PARA);
        stVerifyMessagePara.dwMsgAndCertEncodingType = X509_ASN_ENCODING | PKCS_7_ASN_ENCODING;
        stVerifyMessagePara.pfnGetSignerCertificate = nullptr;
        stVerifyMessagePara.pvGetArg = nullptr;

        DWORD MessageSizeArray[1];
        const BYTE* MessageArray[1];

        MessageArray[0] = (const BYTE*)data.data();
        MessageSizeArray[0] = data.size();

        if (!CryptVerifyDetachedMessageSignature(&stVerifyMessagePara, 0, (const BYTE*)signature.data(),
                signature.size(), 1, MessageArray, MessageSizeArray, nullptr)) {
            if (GetLastError() == (DWORD)NTE_BAD_SIGNATURE)
                return false;
            throw CPCSPException("<e499e798> Cannot verify signature");
        }
        return true;
    });
}

}
}
}

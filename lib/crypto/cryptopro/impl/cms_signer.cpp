#include "cms_signer.h"

#include <cpcsp/WinCryptEx.h>

#include <lib/core/exception.h>
#include <lib/core/finalize.h>
#include <lib/core/wrapper.h>

#include "config.h"
#include "crypto_context_provider.h"
#include "mutex.h"
#include "tools.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

namespace {

/// Получение OID алгоритма вычисления хэш-функции по OID алгоритма ключа шифрования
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

/// Создание контекста сертификата по имени, псевдониму или ID ключа
Wrapper<PCCERT_CONTEXT> createCertContext(
    const ContextPtr& ctx, const CryptoContextProviderNNPtr& cryptoContextProvider, const QString& keyName)
{
    // открываем крипто-контекст по имени ключа
    auto prov = cryptoContextProvider->openByName(ctx, keyName);

    // получаем контекст сертификата из открытого крипто-контекста
    auto certCtx = getCertCtxFromProv(prov.hProv, prov.keySpec);

    addAuditAttrsFromProv(ctx, prov, *certCtx);

    // добавляем в контекст сертификата информацию о приватном ключе
    CERT_KEY_CONTEXT privateKeyInfo;
    memset(&privateKeyInfo, 0, sizeof(CERT_KEY_CONTEXT));
    privateKeyInfo.cbSize = sizeof(privateKeyInfo);
    privateKeyInfo.hCryptProv = *prov.hProv;
    privateKeyInfo.dwKeySpec = prov.keySpec;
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

Data CMSSigner::sign(const ContextPtr& ctx, const Data& data, const QString& keyName) const
{
    return handleCSPErrorAndResetCache(opts.cryptoContextProvider, keyName, [&]() {
        auto lock = opts.mutex->getLock();
        // создаем контекст сертификата
        auto certCtx = createCertContext(ctx, opts.cryptoContextProvider, keyName);
        PCCERT_CONTEXT pCertCtx = *certCtx;

        // проверяем валидность сертификата
        checkCertificateValidityPeriod(pCertCtx);

        // проверяем валидность сертификата
        if (opts.config->validateCertChain)
            verifyCertificateChain(pCertCtx);
        // проверяем применимость ключа сертификата
        if (opts.config->checkCertKeyUsage)
            checkCertificateKeyUsage(pCertCtx->pCertInfo, { CertKeyUsage::DIGITAL_SIGNATURE });

        // заполняем необходимые поля структуры для вычисления CMS подписи
        CRYPT_SIGN_MESSAGE_PARA stSignMessagePara;
        ZeroMemory(&stSignMessagePara, sizeof(CRYPT_SIGN_MESSAGE_PARA));
        stSignMessagePara.cbSize = sizeof(CRYPT_SIGN_MESSAGE_PARA);
        stSignMessagePara.dwMsgEncodingType = X509_ASN_ENCODING | PKCS_7_ASN_ENCODING;
        stSignMessagePara.pSigningCert = *certCtx;
        stSignMessagePara.HashAlgorithm.pszObjId
            = (char*)getHashOidByKeyOid(pCertCtx->pCertInfo->SubjectPublicKeyInfo.Algorithm.pszObjId);
        stSignMessagePara.rgpMsgCert = &pCertCtx;
        stSignMessagePara.cMsgCert = 1;

        DWORD messageSizeArray[1];
        const BYTE* messageArray[1];
        messageSizeArray[0] = data.size();
        messageArray[0] = (const BYTE*)data.constData();

        // вычисление подписи
        DWORD signatureSize;

        // вычисляем размер подписи
        if (!CryptSignMessage(&stSignMessagePara, true, 1, messageArray, messageSizeArray, nullptr, &signatureSize))
            throw CPCSPException("<ae8ff695> Cannot get signature size");

        // получаем данные подписи
        Data signature(signatureSize, 0);
        if (!CryptSignMessage(
                &stSignMessagePara, true, 1, messageArray, messageSizeArray, (BYTE*)signature.data(), &signatureSize))
            throw CPCSPException("<89c6f8cb> Cannot sign");

        return signature;
    });
}
struct GetSignerCertificateRequest {
    const ContextPtr& ctx;
    const CryptoContextProviderNNPtr& cryptoContextProvider;
    const QString& keyName;
};

PCCERT_CONTEXT getSignerCertificate(
    void* pvGetArg, DWORD dwCertEncodingType, PCERT_INFO pSignerId, HCERTSTORE hMsgCertStore)
{
    auto req = (GetSignerCertificateRequest*)pvGetArg;
    auto certCtx = createCertContext(req->ctx, req->cryptoContextProvider, req->keyName);
    return certCtx.take();
}

bool CMSSigner::verify(const ContextPtr& ctx, const Data& data, const Data& signature, const QString& keyName) const
{
    // TODO: использовать для проверки переданный сертификат, а не встроенный в CMS подпись
    return handleCSPErrorAndResetCache(opts.cryptoContextProvider, keyName, [&]() {
        auto lock = opts.mutex->getLock();

        auto req = GetSignerCertificateRequest {
            .ctx = ctx,
            .cryptoContextProvider = opts.cryptoContextProvider,
            .keyName = keyName,
        };

        // заполнение структуры проверки подписи
        CRYPT_VERIFY_MESSAGE_PARA stVerifyMessagePara;
        ZeroMemory(&stVerifyMessagePara, sizeof(CRYPT_VERIFY_MESSAGE_PARA));
        stVerifyMessagePara.cbSize = sizeof(CRYPT_VERIFY_MESSAGE_PARA);
        stVerifyMessagePara.dwMsgAndCertEncodingType = X509_ASN_ENCODING | PKCS_7_ASN_ENCODING;
        stVerifyMessagePara.pfnGetSignerCertificate = &getSignerCertificate;
        stVerifyMessagePara.pvGetArg = (void*)&req;

        DWORD messageSizeArray[1];
        const BYTE* messageArray[1];

        messageSizeArray[0] = data.size();
        messageArray[0] = (const BYTE*)data.data();

        // проверка подписи
        if (!CryptVerifyDetachedMessageSignature(&stVerifyMessagePara, 0, (const BYTE*)signature.data(),
                signature.size(), 1, messageArray, messageSizeArray, nullptr)) {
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

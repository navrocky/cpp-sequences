#include "signer.h"

#include <cpcsp/CSP_WinCrypt.h>
#include <cpcsp/CSP_WinDef.h>
#include <cpcsp/WinCryptEx.h>

#include <lib/audit/common_attrs.h>
#include <lib/audit/log.h>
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

/// Вычисление хэш для переданных данных и возврат хэш-объекта
Wrapper<HCRYPTHASH> calcHash(HCRYPTPROV hProv, ALG_ID algId, const Data& data)
{
    // создание хэш-объекта
    HCRYPTHASH hHash;
    if (!CryptCreateHash(hProv, algId, 0, 0, &hHash))
        throw CPCSPException("<9763137a> Error during CryptCreateHash");
    auto wrapped = wrap(hHash, [](const auto& h) { CryptDestroyHash(h); });

    // загрузка данных в хэш-объект для вычисления хэш
    if (!CryptHashData(hHash, (const BYTE*)(data.data()), data.size(), 0))
        throw CPCSPException("<d14294e9> Error during CryptHashData");

    return wrapped;
}

/// Загрузка в хэш-объект данных вычисленного хэш и возврат объекта
Wrapper<HCRYPTHASH> loadHash(HCRYPTPROV hProv, ALG_ID algId, const Data& hashData)
{
    // создание хэш-объекта
    HCRYPTHASH hHash;
    if (!CryptCreateHash(hProv, algId, 0, 0, &hHash))
        throw CPCSPException("<cce69420> Error during CryptCreateHash");
    auto wrapped = wrap(hHash, [](const auto& h) { CryptDestroyHash(h); });

    // проверка на размер данных, они должны соответствовать размеру хэш для указанного алгоритма
    auto hashSizeData = getCryptFuncNumericResult<uint32_t>(
        [&](auto data, auto dataLen) { return CryptGetHashParam(hHash, HP_HASHSIZE, data, dataLen, 0); },
        "<6da6cf0b> CryptGetHashParam");
    if (static_cast<size_t>(hashData.size()) != hashSizeData)
        throw Core::IllegalArgumentException(
            QString("<22c9af40> Invalid hash size. Expected %1 bytes").arg(hashSizeData));

    // загрузка вычисленного хэш в хэш-объект
    if (!CryptSetHashParam(hHash, HP_HASHVAL, (BYTE*)hashData.data(), 0))
        throw CPCSPException("<71e5896c> CryptSetHashParam");

    return wrapped;
}

/// Получение строки идентификатора алгоритма из открытого крипто-контекста
QString getSignatureAlgorithm(const Wrapper<HCRYPTPROV>& prov, DWORD keySpec)
{
    // Получаем информацию об открытом ключе
    DWORD keyInfoSize = 0;
    if (!CryptExportPublicKeyInfo(*prov, keySpec, Encoding, nullptr, &keyInfoSize))
        throw CPCSPException("<10de94fd> CryptExportPublicKeyInfo");

    auto keyInfo = static_cast<PCERT_PUBLIC_KEY_INFO>(malloc(keyInfoSize));
    finalize { free(keyInfo); };

    if (!CryptExportPublicKeyInfo(*prov, keySpec, Encoding, keyInfo, &keyInfoSize))
        throw CPCSPException("<f476a203> CryptExportPublicKeyInfo");

    // Получаем алгоритм открытого ключа
    auto keyAlgId = keyInfo->Algorithm.pszObjId;

    // FIXME: Удалить после проверки работоспособности варианта получения алгоритма подписи из алгоритма ключа
    // // получаем контекст сертификата из крипто-контекста
    // auto certCtx = getCertCtxFromProv(prov, keySpec);

    // // получение идентификатора алгоритма подписи из сертификата
    // auto certAlgId = (*certCtx)->pCertInfo->SignatureAlgorithm.pszObjId;
    return keyAlgId;
}

/// сопоставление алгоритма подписи с алгоритмом хэширования
ALG_ID getHashAlgForSignAlg(const QString& alg)
{
    if (alg == szOID_CP_GOST_R3411_12_256_R3410 || alg == szOID_CP_GOST_R3410_12_256)
        return CALG_GR3411_2012_256;
    if (alg == szOID_CP_GOST_R3411_12_512_R3410 || alg == szOID_CP_GOST_R3410_12_512)
        return CALG_GR3411_2012_512;
    if (alg == szOID_RSA_RSA)
        return CALG_SHA_256;
    if (alg == szOID_RSA_SHA256RSA)
        return CALG_SHA_256;
    if (alg == szOID_RSA_SHA384RSA)
        return CALG_SHA_384;
    if (alg == szOID_RSA_SHA512RSA)
        return CALG_SHA_512;
    throw Core::Exception(
        Core::StdError::IllegalArgument, QString("<547be1c4> Unsupported signature algorithm: %1").arg(alg));
}

/// Импортирование публичного ключа в открытый крипто-контекст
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

struct CryptoCtxAndKey {
    CryptoContext prov;
    Wrapper<HCRYPTKEY> pubKey;
    Wrapper<PCCERT_CONTEXT> certCtx;
    QString pubKeyAlg;
};

/// Открытие крипто-контекста по имени ключевого контейнера, возврат контекста, публичного ключа и алгоритма подписи
/// публичного ключа
CryptoCtxAndKey getCryptoCtxAndKey(const ContextPtr& ctx, const Signer::Opts& opts, const QString& keyName)
{
    CryptoCtxAndKey res;
    auto cert = opts.config ? loadCertFromStore(cpp::assume_not_null(opts.config), keyName) : Wrapper<PCCERT_CONTEXT>();
    if (cert.isNotEmpty()) {
        res.prov = opts.cryptoContextProvider->openEmpty();
        res.pubKey = importPublicKey(*res.prov.hProv, *cert);
        res.pubKeyAlg = (*cert)->pCertInfo->SignatureAlgorithm.pszObjId;
        res.certCtx = cert;
    } else {
        res.prov = opts.cryptoContextProvider->openByName(ctx, keyName);
        HCRYPTKEY hKey;
        if (!CryptGetUserKey(*res.prov.hProv, res.prov.keySpec, &hKey))
            throw CPCSPException("<0eb19c9e> Cannot get public key");
        res.pubKey = wrap(hKey, [](auto h) {
            if (!CryptDestroyKey(h))
                throw CPCSPException("<3a771a7e>");
        });
        res.pubKeyAlg = getSignatureAlgorithm(res.prov.hProv, res.prov.keySpec);
        res.certCtx = getCertCtxFromProv(res.prov.hProv, res.prov.keySpec);
    }
    return res;
}

/// Нормализация подписи. В разных сценариях используется прямое либо развернутое представление подписи
Data normalizeSignature(const Data& signature, bool reverse)
{
    if (!reverse)
        return signature;
    auto reversed = signature;
    std::reverse(reversed.begin(), reversed.end());
    return reversed;
}

void checkCertificate(const ConfigPtr& config, PCCERT_CONTEXT certCtx)
{
    if (!config)
        return;

    // проверяем валидность сертификата
    if (config->checkCertValidity)
        checkCertificateValidityPeriod(certCtx);
    // проверяем валидность сертификата
    if (config->validateCertChain)
        verifyCertificateChain(certCtx);
    // проверяем применимость ключа сертификата
    if (config->checkCertKeyUsage)
        checkCertificateKeyUsage(certCtx->pCertInfo, { CertKeyUsage::DIGITAL_SIGNATURE });
}

}

Signer::Signer(const Opts& opts)
    : opts(opts)
{
}

Data Signer::sign(const ContextPtr& ctx, const Data& data, const QString& keyName, const SignOpts& signOpts) const
{
    return handleCSPErrorAndResetCache(opts.cryptoContextProvider, keyName, [&]() {
        auto lock = opts.mutex->getLock();
        // открытие крипто-контекста
        auto prov = opts.cryptoContextProvider->openByName(ctx, keyName);

        auto certCtx = getCertCtxFromProv(prov.hProv, prov.keySpec);

        // проверяем сертификат
        checkCertificate(opts.config, *certCtx);

        // добавление информации о крипто-контексте в журнал аудита
        addAuditAttrsFromProv(ctx, prov, *certCtx);

        // вычисляем хэш от переданных данных используя алгоритм, основанный на алгоритме подписи сертификата
        auto hashAlgId = getHashAlgForSignAlg(getSignatureAlgorithm(prov.hProv, prov.keySpec));
        auto hash = calcHash(*prov.hProv, hashAlgId, data);

        // вычисление подписи от ранее полученного хэш данных
        auto signature = getCryptFuncResultData(
            [&](auto data, auto dataLen) { return CryptSignHash(*hash, prov.keySpec, nullptr, 0, data, dataLen); },
            "<b0ec6c5b> CryptSignHash");

        // нормализуем подпись
        return normalizeSignature(signature, signOpts.reverseSignature);
    });
}

Data Signer::signHash(
    const ContextPtr& ctx, const Data& hashData, const QString& keyName, const SignHashOpts& signHashOpts) const
{
    return handleCSPErrorAndResetCache(opts.cryptoContextProvider, keyName, [&]() {
        auto lock = opts.mutex->getLock();
        // открытие крипто-контекста
        auto cryptoCtx = opts.cryptoContextProvider->openByName(ctx, keyName);

        auto certCtx = getCertCtxFromProv(cryptoCtx.hProv, cryptoCtx.keySpec);

        // проверяем сертификат
        checkCertificate(opts.config, *certCtx);

        // добавление информации о крипто-контексте в журнал аудита
        addAuditAttrsFromProv(ctx, cryptoCtx, *certCtx);

        // определяем алгоритм хэширования, основанный на алгоритме подписи сертификата
        auto hashAlgId = getHashAlgForSignAlg(getSignatureAlgorithm(cryptoCtx.hProv, cryptoCtx.keySpec));

        // загружаем данные вычисленного хэш в хэш-объект
        auto hash = loadHash(*cryptoCtx.hProv, hashAlgId, hashData);

        // производим подись хэш-объекта
        auto signature = getCryptFuncResultData(
            [&](auto data, auto dataLen) { return CryptSignHash(*hash, cryptoCtx.keySpec, nullptr, 0, data, dataLen); },
            "<e406c9bb> CryptSignHash");

        // нормализуем подпись
        return normalizeSignature(signature, signHashOpts.reverseSignature);
    });
}

bool verifyImpl(const Data& data, const Data& signature, HCRYPTPROV prov, PCCERT_CONTEXT certCtx, HCRYPTKEY pubKey,
    const QString& pubKeyAlg, const VerifyOpts& verifyOpts, const ConfigPtr& config)
{
    checkCertificate(config, certCtx);

    // определяем алгоритм хэширования, основанный на алгоритме подписи сертификата
    auto hashAlgId = getHashAlgForSignAlg(pubKeyAlg);
    // вычисляем хэш
    auto hash = calcHash(prov, hashAlgId, data);

    // нормализуем подпись
    auto normalizedSignature = normalizeSignature(signature, verifyOpts.reverseSignature);

    // проверяем подпись
    if (!CryptVerifySignature(
            *hash, (const BYTE*)normalizedSignature.data(), normalizedSignature.size(), pubKey, nullptr, 0)) {
        if (GetLastError() == (DWORD)NTE_BAD_SIGNATURE)
            return false;
        throw CPCSPException("<a3880c27> Cannot verify signature");
    }
    return true;
}

bool Signer::verify(const ContextPtr& ctx, const Data& data, const Data& signature, const QString& keyName,
    const VerifyOpts& verifyOpts) const
{
    return handleCSPErrorAndResetCache(opts.cryptoContextProvider, keyName, [&]() {
        auto lock = opts.mutex->getLock();
        // открываем крипто-контекст по имени ключевого контейнера
        auto cryptoCtxAndKey = getCryptoCtxAndKey(ctx, opts, keyName);

        // добавление информации о крипто-контексте в журнал аудита
        addAuditAttrsFromProv(ctx, cryptoCtxAndKey.prov, *cryptoCtxAndKey.certCtx);

        // проверяем подпись
        return verifyImpl(data, signature, *cryptoCtxAndKey.prov.hProv, *cryptoCtxAndKey.certCtx,
            *cryptoCtxAndKey.pubKey, cryptoCtxAndKey.pubKeyAlg, verifyOpts, opts.config);
    });
}

bool Signer::verify(const ContextPtr& ctx, const Data& data, const Data& signature, const Data& cert,
    const VerifyOpts& verifyOpts) const
{
    auto lock = opts.mutex->getLock();
    // открываем пустой крипто-контекст
    auto prov = opts.cryptoContextProvider->openEmpty();

    // открываем контекст сертификата по данным сертификата
    auto certCtx = CertCreateCertificateContext(Encoding, (const BYTE*)cert.data(), cert.size());
    finalize
    {
        if (!CertFreeCertificateContext(certCtx))
            throw CPCSPException("<3b75902e>");
    };

    // импортируем публичный ключ
    auto pubKey = importPublicKey(*prov.hProv, certCtx);
    // получаем алгоритм подписи сертификата
    auto pubKeyAlg = certCtx->pCertInfo->SignatureAlgorithm.pszObjId;

    // добавление информации о крипто-контексте в журнал аудита
    addAuditAttrsFromProv(ctx, prov, certCtx);

    // проверяем подпись
    return verifyImpl(data, signature, *prov.hProv, certCtx, *pubKey, pubKeyAlg, verifyOpts, opts.config);
}

bool Signer::verifyHash(const ContextPtr& ctx, const Data& hashData, const Data& signature, const QString& keyName,
    const VerifyOpts& verifyOpts) const
{
    return handleCSPErrorAndResetCache(this->opts.cryptoContextProvider, keyName, [&]() {
        auto lock = opts.mutex->getLock();
        // открываем крипто-контекст по имени ключевого контейнера
        auto cryptoCtxAndKey = getCryptoCtxAndKey(ctx, opts, keyName);

        checkCertificate(opts.config, *cryptoCtxAndKey.certCtx);

        // определяем алгоритм хэширования, основанный на алгоритме подписи сертификата
        auto hashAlgId = getHashAlgForSignAlg(cryptoCtxAndKey.pubKeyAlg);
        // вычисляем хэш
        auto hash = loadHash(*cryptoCtxAndKey.prov.hProv, hashAlgId, hashData);

        // нормализуем подпись
        auto normalizedSignature = normalizeSignature(signature, verifyOpts.reverseSignature);

        // добавление информации о крипто-контексте в журнал аудита
        addAuditAttrsFromProv(ctx, cryptoCtxAndKey.prov, *cryptoCtxAndKey.certCtx);

        // проверяем подпись
        if (!CryptVerifySignature(*hash, (const BYTE*)normalizedSignature.data(), normalizedSignature.size(),
                *cryptoCtxAndKey.pubKey, nullptr, 0)) {
            if (GetLastError() == (DWORD)NTE_BAD_SIGNATURE)
                return false;
            throw CPCSPException("<ffca1ac5> Cannot verify signature");
        }

        return true;
    });
}

}
}
}

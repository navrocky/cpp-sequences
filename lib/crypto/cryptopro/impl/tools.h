#pragma once

#include <QDateTime>
#include <QString>

#include <cpcsp/CSP_WinCrypt.h>
#include <cpcsp/WinCryptEx.h>

#include <lib/core/context.h>
#include <lib/core/exception.h>
#include <lib/core/required_ptr.h>
#include <lib/core/thread_cache.h>
#include <lib/core/wrapper.h>

#include "../../definitions.h"
#include "../../key_containers.h"
#include "crypto_context.h"
#include "definitions.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

/// Тип крипто-провайдера по умолчанию
/// На данный момент provType похоже игнорируется библиотекой КриптоПРО, таким образом например мы можем открыть
/// контейне с ключом типа GOST_2012_256 провайдером PROV_RSA_AES
static const auto DefaultProvType = PROV_GOST_2012_256;

/// Кодировка по умолчанию для всех вызовов функций CSP
static const auto Encoding = PKCS_7_ASN_ENCODING | X509_ASN_ENCODING;

/// Исключение работы с CSP, содержит в себе детализацию ошибки из CSP
class CPCSPException : public Core::Exception {
public:
    CPCSPException(const QString& type, const QString& msg);
    CPCSPException(const QString& msg);
};

/// Загрузка сертификата из хранилища сертификатов по имени
/// @return контекст сертификата
Wrapper<PCCERT_CONTEXT> loadCertFromStore(const ConfigNNPtr& config, const QString& certAlias);

/// Загрузка сертификата из открытого крипто-контекста
Wrapper<PCCERT_CONTEXT> getCertCtxFromProv(const Wrapper<HCRYPTPROV>& hProv, DWORD keySpec);

/// Формирование полного имени крипто-контейнера, которое включает его группу
QString getContainerFullName(const QString& group, const QString& name);

/// Получение информации о PIN коде из открытого крипто-контейнера
CRYPT_PIN_INFO getPinInfo(HCRYPTPROV prov);

/// Получение результата массива данных возвращаемого функцией КриптоПро
Data getCryptFuncResultData(
    const std::function<bool(BYTE* pbData, DWORD* pdwDataLen)>& func, const QString& errorMessage);

/// Получение числа возвращаемого функцией КриптоПро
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

// Парсинг строки субъекта или издателя на составные части
std::vector<std::pair<QString, QString>> parseX500Name(const QString& name);

/// Конвертация даты
QDateTime fileTimeToDateTime(const FILETIME& t);

/// Проверка валидности сертификата по текущей дате
void checkCertificateValidityPeriod(PCCERT_CONTEXT ctx);

/// Проверка цепочки сертификатов
void verifyCertificateChain(PCCERT_CONTEXT certCtx);

enum class CertKeyUsage {
    DATA_ENCIPHERMENT,
    /// Цифровая подпись
    DIGITAL_SIGNATURE,
    KEY_AGREEMENT,
    KEY_CERT_SIGN,
    KEY_ENCIPHERMENT,
    NON_REPUDIATION,
    OFFLINE_CRL_SIGN,
};

/// Проверка применимости ключа сертификата
void checkCertificateKeyUsage(PCERT_INFO certInfo, const std::set<CertKeyUsage>& flags);

/// Получение имени из блоба
QString getCertName(DWORD certEncodingType, CERT_NAME_BLOB& name, DWORD strType);

/// Формирование полного имени (FQCN) крипто-контейнера по имени хранилища и имени контейнера
QString getContainerPath(const QString& keyStore, const QString& certAlias);

/// Добавление в аудит идентификаторы сертификата, владельца
void addAuditAttrsFromProv(const ContextPtr& ctx, const CryptoContext& cryptoCtx, PCCERT_CONTEXT certCtx);

struct ParsedFqcnName {
    QString storage;
    QString keyName;
};

/// Разбор FQCN имени (\\\\.\\Aktiv Rutoken lite 00 00\\e72ec23ed-0f81-d48a-7d59-8d733c7458c)
ParsedFqcnName parseFqcnName(const QString& fqcnName);

}
}
}

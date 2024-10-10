#pragma once

#include <optional>
#include <variant>
#include <vector>

#include <QDateTime>
#include <QString>
#include <QVariantMap>

namespace CpDss {

using IntID = int32_t;

enum class SignatureType {
    CAdES = 2,
    CMS = 5,
    PDF = 3,
    MSOffice = 4,
    XMLDSig = 0,
    GOST3410 = 1,
};

// Компонент различительного имени
struct SubjectNameComponent {
    // Компонент обязателен к заполнению
    bool isRequired;
    // Порядок компонента в списке
    int order = 0;
    // Объектный идентификатор компонента
    QString oid;
    // Отображаемое имя компонента
    QString name;
    // Строковый идентификатор компонента
    QString stringIdentifier;
    // Значение компонента
    std::optional<QString> value;
};

// Информация о документе
// Описание структуры: https://dss.cryptopro.ru/docs/articles/rest/signserver/structs/dsspolicy.html
struct Policy {

    enum class PinCodeMode {
        // Установка пин-кода опциональна.
        Allow,
        // Установка пин-кода обязательна.
        Required,
        // Установка пин-кода запрещена.
        Forbid,
    };

    enum class TransactionConfirmation {
        NotSet,
    };

    enum class DSSCAType {
        // Модуль интеграции с КриптоПро УЦ 1.5
        CryptoProCA15Enroll = 0,
        // Модуль интеграции с КриптоПро УЦ 2.0
        CryptoProCA20Enroll = 1,
        // Модуль интеграции со сторонним Удостоверяющего Центра (Offline).
        DSSOutOfBandEnroll = 2,
    };

    enum class CertificateValidationMode {
        // Статус сертификата будет получен из УЦ (только для КриптоПро УЦ 2.0)
        CertificateAuthority,
        // Статус сертификатов проверяется по кэшированным CRL, но в случае истечения срока действия CRL будет сделана
        // попытка скачать актуальный CRL
        ChainOnline,
        // Статус сертификатов проверяется по кэшированным CRL
        ChainOffline,
        // Статус сертификата не проверяется
        NoCheck,
        // Статус сертификата будет запрошен у подключенной службы OCSP
        OCSP,
    };

    enum class X509RevocationFlag {
        // Проверять всю цепочку сертификатов за исключением корневого
        ExcludeRoot
    };

    struct CertExtensionData {
        // Объектный идентификатор расширения сертификата
        QString oid;
        // Закодированное значение расширения сертификата
        QByteArray value;
        // Флаг, показывающий, является ли расширение критичным
        bool critical = false;
    };

    struct DssCryptoProviderInfo {
        // Идентификатор криптопровайдера
        int provType = 0;
        // Число, обозначающее порядок в списке. Провайдер с наибольшим порядком является провайдером по умолчанию
        int priority = 0;
    };

    struct CaPolicy {
        // Доступен ли УЦ для создания запросов (фактически всегда равно true, так как сервер подписи отдает список
        // только активных УЦ)
        bool active = false;
        // Режим работы обработчика Удостоверяющего Центра.
        bool allowUserMode = false;
        // Тип модуля интеграции с Удостоверяющим Центром.
        DSSCAType caType = DSSCAType::CryptoProCA15Enroll;
        // Соответствие шаблона сертификата и доступных криптопровайдеров
        std::map<QString, std::vector<DssCryptoProviderInfo>> cryptoProviderInfos;
        // Словарь шаблонов сертификатов в формате {“Наименование шаблона”, {Список OID}}
        std::map<QString, std::vector<QString>> ekuTemplates;
        // Список расширений сертификата, которые попадут в запрос на сертификат
        std::vector<CertExtensionData> extensionsPolicy;
        // Идентификатор Удостоверяющего Центра
        int id = 0;
        // Отображаемое имя Удостоверяющего Центра
        QString name;
        // Шаблон различительного имени пользователя. Содержит список компонентов различительного имени, их порядок и
        // обязательность
        std::vector<SubjectNameComponent> namePolicy;
        // Режим проверки цепочки сертификатов. 0 - Проверять только последний сертификат в цепочке,
        // 1 - Проверять всю цепочку сертификатов,
        // 2 - Проверять всю цепочку сертификатов за исключением корневого
        X509RevocationFlag revocationFlag;
        // Разрешено ли редактировать шаблон запроса на сертификат (если false, то данные берутся из первого запроса на
        // сертификат)
        bool snChangesEnable = false;
        // Значение, показывающее, отображать ли данный модуль в веб-интерфейсе
        bool showInUi;
        CertificateValidationMode validationMode;
    };

    using Guid = QString;

    struct CSPsPolicy {
        // ID криптопровайдера
        Guid id;
        // ID группы криптопровайдера в БД
        Guid groupID;
        // Метод хранения закрытых ключей пользователей
        int typeID = 0;
        // Название криптопровайдера (Crypto API)
        QString providerName;
        // Тип криптопровайдера (Crypto API)
        int providerType = 0;
        // Длина ключа
        int keyLength = 0;
        // Алгоритмы хэширования, поддерживаемые криптопровайдером
        std::vector<QString> hashAlgorithms;
        // Отображаемое имя криптопровайдера
        QString description;
        // Идентификаторы поддерживаемых наборов параметров алгоритма
        std::vector<QString> supportedParamSets;
    };

    struct ActionPolicy {
        // Типы транзакций
        enum class Action {
            // Подтверждение входа пользователя
            Issue = 1,
            // Подпись документа
            SignDocument = 2,
            // Подпись пакета документов
            SignDocuments = 4,
            // Расшифрование докумета
            DecryptDocument = 8,
            // Создание запроса на сертификат
            CreateRequest = 16,
            // Смена ПИН-кода на закрытый ключ сертификата
            ChangePin = 32,
            // Перевыпуск сертификата
            RenewCertificate = 64,
            // Аннулирование сертификата
            RevokeCertificate = 128,
            // Приостановление действия сертификата
            HoldCertificate = 256,
            // Возобновление действия сертификата
            UnholdCertificate = 512,
            // Удаление сертификата
            DeleteCertificate = 1024,
            // Создание ключа согласования (CloudCSP)
            PrivateKeyAccess = 2048,
        };

        // Тип действия
        Action action;
        // Отображаемое имя действия
        QString displayName;
        // Идентификатор действия (является идентификатором соответствующего утверждения)
        QString uri;
        // Требование двухфакторной аутентификации. True – требуется, False – не требуется.
        bool mfaRequired = false;
    };

    // TSP служба
    struct TspService {
        // Идентификатор службы
        QString name;
        // Отображаемое имя службы
        QString title;
        // Адрес службы
        QString url;
    };

    // Шаблон подписи
    struct ProcessingTemplateInfo {
        // Идентификатор шаблона подписи
        int id;
        // Описание шаблона подписи
        QString description;
        // не документировано
        std::vector<int> processingRulesIds;
    };

    // Политика подтверждения операций Сервера Подписи.
    std::vector<ActionPolicy> actionPolicy;
    // Запрет подписи хэш-значения
    bool allowHashSigning = true;
    // Можно ли использовать незарегистрированные на Сервисе Подписи службы TSP
    bool allowThirdPartyTsp = false;
    // Список типов подписи, зарегистрированных на Сервере Подписи.
    std::vector<SignatureType> allowedSignatureTypes;
    // Список удостоверяющих центров, настроенных на Сервере Подписи.
    std::vector<CaPolicy> caPolicy;
    // Список криптопровайдеров настроенных на Сервисе Подписи.
    std::vector<CSPsPolicy> cspsPolicy;
    // Режим установки пин-кода на контейнер закрытого ключа.
    PinCodeMode pinCodeMode = PinCodeMode::Allow;
    // Список шаблонов подписи
    std::vector<ProcessingTemplateInfo> processingTemplates;
    // Не документировано
    TransactionConfirmation transactionConfirmation = TransactionConfirmation::NotSet;
    // Список TSP служб, настроенных на Сервере Подписи.
    std::vector<TspService> tspServices;
};

// DSS Сертификат
// Описание структуры: https://dss.cryptopro.ru/docs/articles/rest/signserver/structs/certstruct.html
struct Certificate {

    // Статус сертификата
    struct Status {
        // Статус сертификата
        enum class StatusEnum {
            // Нет информации о статусе сертификата
            Null,
            // Сертификат действителен
            Active,
            // Сертификат отозван
            Revoked,
            // Действие сертификата приостановлено
            Hold,
            // Недействительный
            NotValid,
            // Модуль интеграции с Удостоверяющим Центром не смог обработать сертификат:
            //   - получить статус
            //   - отозвать
            //   - восстановить
            //   - и т.п
            OutOfOrder,
        };

        struct RevokationInfo {
            // TODO
        };

        // Статус сертификата
        StatusEnum value = StatusEnum::Active;
        // Сведения об аннулировании/приостановлении сертификата
        std::optional<RevokationInfo> revocationInfo;
        // Идентификатор действующего сертификата
        int activeCertId = 0;
        // ПИН-код на закрытый ключ действующего сертификата
        std::optional<QString> pinCode;
    };

    enum class Type {
        // Сертификат с хранением закрытого ключа на сервере DSS
        ServerSide,
        // Сертификат с хранением закрытого ключа у пользователя
        // На носителе (токене, реестре и т.п.) или мобильном устройстве пользователя
        ClientSide,
    };

    // Тип размещения ключа пользователя
    enum class KeyStorageType {
        // Хранением закрытого ключа на сервере DSS
        Server,
        // Хранением закрытого ключа в Мобильном Устройстве пользователя
        Mobile,
        // Хранением закрытого ключа на носителе (токене, реестре и т.п.) пользователя.
        // Тип используется при установке сертификата через Веб-интерфейс DSS Lite.
        UserKeyCarrier,
    };

    struct BaseKeyStorageInfo {
        KeyStorageType storageType;
    };

    struct ServerKeyStorageInfo : public BaseKeyStorageInfo {
        KeyStorageType storageType = KeyStorageType::Server;
    };

    struct UserKeyCarrierKeyStorageInfo : public BaseKeyStorageInfo {
        KeyStorageType storageType = KeyStorageType::UserKeyCarrier;
    };

    struct MobileKeyStorageInfo : public BaseKeyStorageInfo {
        KeyStorageType storageType = KeyStorageType::Mobile;
    };

    using KeyStorageInfo = std::variant<ServerKeyStorageInfo, UserKeyCarrierKeyStorageInfo, MobileKeyStorageInfo>;

    // Идентификатор сертификата на Сервисе Подписи
    IntID id = 0;

    // Закодированное различительное имя субъекта
    QString dName;

    // Имя субъекта сертификата
    std::vector<SubjectNameComponent> subjectName;

    // Имя издателя сертификата
    std::vector<SubjectNameComponent> issuerName;

    // Отпечаток сертификата (hex-строка)
    QString thumbprint;

    // Действителен с (Unix-time)
    int validFrom = 0;

    // Действителен до (Unix-time)
    int validTo = 0;

    // Cертификат в формате X.509 закодированный в Base64
    QString certificateBase64;

    // Статус сертификата
    Status status;

    // Сертификат назначен по умолчанию
    bool isDefault = false;

    // Идентификатор удостоверяющего центра, к которому направлен запрос на сертификат
    IntID certificateAuthorityID;

    // Идентификатор криптопровайдера
    QString cspID;

    // Список поддерживаемых хэш-алгоритмов
    std::vector<QString> hashAlgorithms;

    // Имя криптопровайдера, использованного при создании закрытого ключа
    std::optional<QString> providerName;

    // Тип криптопровайдера, использованного при создании закрытого ключа
    int providerType = 0;

    // Начало срока действия закрытого ключа сертификата
    QDateTime privateKeyNotAfter;

    // Окончание срока действия закрытого ключа сертификата
    QDateTime privateKeyNotBefore;

    // Наличие ПИН-кода на закрытый ключ сертификата
    bool hasPin = false;

    // Дружественное имя сертификата
    QString friendlyName;

    // Тип хранения ключа пользователя
    Type certificateType = Type::ServerSide;

    // (флаг) Размещение ключа пользователя.
    KeyStorageType storage;

    // Сведения о размещение ключа пользователя
    std::vector<KeyStorageInfo> storageInfo;

    // Количество оставшихся попыток ввода ПИН-кода
    int remainingPinAttempts = 10;

    // Незадокументировано
    bool isArchived = false;

    // Незадокументировано. Серийный номер в HEX
    QString serialNumber;

    // Незадокументировано
    QString userId;
};

// Информация о документе
// Описание структуры: https://dss.cryptopro.ru/docs/articles/rest/signserver/structs/docstruct.html
struct Document {

    struct Signature {
        SignatureType type = SignatureType::GOST3410;
        IntID certificateId = 0;
        QString pinCode;
        QVariantMap parameters;
    };

    // Документ (в кодировке Base64)
    QByteArray content;
    // Название документа
    QString name;

    // Информация о подписи документа
    std::optional<Signature> signature;
};

}

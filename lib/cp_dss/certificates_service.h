#pragma once

#include <random>

#include <QJsonValue>

#include <lib/core/context.h>
#include <lib/core/json_tools.h>
#include <lib/core/types.h>
#include <lib/crypto/definitions.h>
#include <lib/db/definitions.h>
#include <lib/key_containers/definitions.h>

#include "definitions.h"
#include "cert_meta_repository.h"

namespace CpDss {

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
        QString value;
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

class CertificatesService {
public:
    struct Opts {
        KeyContainers::KeyContainersServiceNNPtr keyContainersService;
        KeyContainers::UsersInfoRepositoryNNPtr usersInfoRepo;
        Crypto::ProviderNNPtr cryptoProvider;
        CertMetaRepositoryNNPtr certMetaRepo;
        DB::ConnectionNNPtr dbConnection;
    };

    CertificatesService(Opts&& opts);

    std::vector<Certificate> getList(const ContextPtr& ctx);

private:
    CertMeta getCertMetaByContainerId(const DB::RWTransactionPtr& tx, const Id& containerId);

    Opts opts;
    std::mt19937 randomGenerator;
};

}

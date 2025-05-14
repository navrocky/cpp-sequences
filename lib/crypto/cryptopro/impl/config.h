#pragma once

#include <memory>
#include <vector>

#include <QString>

#include <lib/core/config.h>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

/// Конфигурация ключевого контейнера
struct Key {
    Key(const Core::ConfigNode& config);

    /// Опциональное имя хранилища ключевого контейнера (актуально для аппаратных ключевых контейнеров)
    QString store;
    /// Имя ключевого контейнера
    QString name;
    /// Опциональный псевдоним ключевого контейнера
    QString alias;
    /// Опциональный PIN для открытия ключевого контейнера
    QString pin;
    /// Опциональный тип хранимого ключа (exchange, signature). Если не указан, определяется автоматически
    QString type;
};

/// Тип хранилища сертификатов
enum class CertStoreType {
    /// пользовательский
    User,
    /// системный
    System
};

/// Конфигурация сертификата
struct Cert {
    Cert(const Core::ConfigNode& config);

    /// Имя сертификата
    QString name;
    /// Серийный номер сертификата
    QByteArray serial;
};

/// Конфигурация хранилища сертификатов
struct CertStore {
    CertStore(const Core::ConfigNode& config);

    /// Тип хранилища
    CertStoreType type;
    /// Имя хранилища
    QString name;
    /// Список конфигураций для каждого сертификата
    std::vector<Cert> certs;

    /// Поиск конфгиурации сертификата по имени
    const Cert* findCertByName(const QString& name) const;
};
using CertStorePtr = std::shared_ptr<CertStore>;

/// Конфигурация крипто-провайдера,
struct Config {

    Config(const Core::ConfigNode& config);

    /// имя ключевого хранилища по умолчанию
    QString keyStore;

    /// папка расположения ключевого хранилища
    QString keyStoreDir;

    /// конфигурация по ключевым контейнерам
    std::vector<Key> keys;

    /// конфигурация хранилища сертификатов
    CertStorePtr certStore;

    /// запрещение выполнения параллельных криптографических операций (включение эксклюзивной блокировки)
    bool disableParallelQueries = false;

    /// включение использования кэширования открытых крипто-контекстов для ускорения выполнения запросов
    bool useContextCache = true;

    /// включение валидации цепочки сертификатов
    bool validateCertChain = false;

    /// включение проверки применимости ключа сертификата
    bool checkCertKeyUsage = false;

    /// интервал проверки на наличие извлекаемых ключевых контейнеров в миллисекундах
    int checkRemovableIntervalMsec;

    /// поиск ключевого контейнера в конфигурации по имени
    const Key* findKeyByName(const QString& name) const;
};

}
}
}

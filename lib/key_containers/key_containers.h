#pragma once

#include <optional>
#include <set>
#include <vector>

#include <QDateTime>
#include <QString>
#include <QStringList>
#include <QVariant>

#include <lib/audit/log.h>
#include <lib/auth/definitions.h>
#include <lib/auth/roles.h>
#include <lib/core/context.h>
#include <lib/core/id_generator.h>
#include <lib/core/paging.h>
#include <lib/core/required_ptr.h>
#include <lib/core/types.h>
#include <lib/crypto/definitions.h>
#include <lib/db/connection.h>

#include "definitions.h"
#include "users_info.h"

namespace KeyContainers {

enum class KeyType {
    // Хранимый в БД сайнера
    PERSISTENT,
    // Извлекаемый (аппаратный)
    REMOVABLE,
};

KeyType keyTypeFromStr(const QString& s);
QString keyTypeToStr(KeyType t);

struct KeyContainer {
    /// Режим работы двухфакторного подтверждения
    enum class TwoFactorMode {
        /// По умолчанию (используется глобальная настройка)
        DEFAULT,
        /// Включено (принудительно использовать)
        ENABLED,
        /// Выключено (принудительно запретить)
        DISABLED,
    };
    Id id;
    KeyType type;
    QString name;
    QString alias;
    QString pin;
    OptId userInfoId;
    QDateTime createdAt;
    QDateTime updatedAt;
    QString group;
    QVariant metadata;
    /// Режим использования двухфакторки
    TwoFactorMode twoFactorMode = TwoFactorMode::DEFAULT;
};

KeyContainers::KeyContainer::TwoFactorMode twoFactorModeFromStr(const QString& s);
QString twoFactorModeToStr(KeyContainers::KeyContainer::TwoFactorMode mode);

bool operator==(const KeyContainer& k1, const KeyContainer& k2);

struct KeyContainerFile {
    Id id;
    QString name;
    Id keyContainerId;
    QByteArray body;
};

bool operator==(const KeyContainerFile& kcf1, const KeyContainerFile& kcf2);

struct KeyContainersFilter {
    std::set<Id> ids;
    QString idOrNameOrAlias;
    QString name;
    QString serial;
    QString alias;
    std::set<QString> groups;
    QString ownerExternalId;
};

class KeyContainersRepository {
public:
    virtual ~KeyContainersRepository() { }
    virtual size_t count(const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const KeyContainersFilter& filter) = 0;
    virtual std::vector<KeyContainer> findAll(const ContextPtr& ctx, const DB::ROTransactionPtr& tx,
        const KeyContainersFilter& filter = {}, const Paging& paging = {})
        = 0;
    virtual void save(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const KeyContainer& c) = 0;
    virtual void remove(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const Id& id) = 0;
};

class KeyContainerFilesRepository {
public:
    virtual ~KeyContainerFilesRepository() { }
    virtual void save(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const KeyContainerFile& file) = 0;
    virtual std::vector<KeyContainerFile> findByContainerId(
        const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const Id& keyContainerId)
        = 0;
    virtual void deleteByContainerId(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const Id& containerId) = 0;
};

struct NewKeyContainerFile {
    QString name;
    QByteArray body;
};
using NewKeyContainerFiles = std::vector<NewKeyContainerFile>;

struct NewKeyContainer {
    OptQString name;
    OptQString alias;
    OptQString group;
    OptQString pin;
    QVariant metadata;
    NewKeyContainerFiles files;
    std::optional<KeyContainer::TwoFactorMode> twoFactorMode;
};

struct NewRemovableContainer {
    // full qualified имя контейнера
    QString name;
    QString serial;
    OptQString alias;
    OptQString group;
    OptQString pin;
    QVariant metadata;
};

struct UpdateContainer {
    OptQString name;
    OptQString alias;
    OptQString group;
    OptQString pin;
    QVariant metadata;
    std::optional<KeyContainer::TwoFactorMode> twoFactorMode;
};

class CryptoProvider {
public:
    virtual ~CryptoProvider();
    virtual void validate(const ContextPtr& ctx, const Id& id, NewKeyContainer& keyContainer) = 0;
    virtual void validatePin(const ContextPtr& ctx, const Id& id, const QString& pin) = 0;
    virtual void remove(const ContextPtr& ctx, const KeyContainer& keyContainer) = 0;
};

class KeyContainersService {
public:
    struct Opts {
        DB::ConnectionNNPtr dbConnection;
        Core::IdGeneratorNNPtr idGenerator;
        KeyContainersRepositoryNNPtr repository;
        KeyContainerFilesRepositoryNNPtr filesRepository;
        UsersInfoRepositoryNNPtr usersInfoRepository;
        Auth::PermissionsServiceNNPtr permissionsService;
        CryptoProviderNNPtr containerFilesValidator;
    };

    KeyContainersService(const Opts& opts);

    std::vector<KeyContainer> findAll(const ContextPtr& ctx, const KeyContainersFilter& filter = KeyContainersFilter(),
        const Paging& paging = Paging());
    PaginatedResult<KeyContainer> findAllAndCount(const ContextPtr& ctx,
        const KeyContainersFilter& filter = KeyContainersFilter(), const Paging& paging = Paging());
    std::optional<KeyContainer> findById(const ContextPtr& ctx, const Id& id);
    Id upload(const ContextPtr& ctx, const NewKeyContainer& container);
    Id addRemovable(const ContextPtr& ctx, const NewRemovableContainer& container);
    void update(const ContextPtr& ctx, const Id& id, const UpdateContainer& container);
    void deleteById(const ContextPtr& ctx, const Id& id);

private:
    UserInfo findOrCreateUserInfo(const ContextPtr& ctx, const DB::RWTransactionPtr& tx);
    Auth::Permission::GroupSpecifier checkPermissionsForFind(const ContextPtr& ctx, KeyContainersFilter& filter);

    void checkExistingName(const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const QString& name,
        const QString& group, const Id& skipId);
    void checkExistingAlias(const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const QString& alias,
        const QString& group, const Id& skipId);

    Opts opts;
};

}

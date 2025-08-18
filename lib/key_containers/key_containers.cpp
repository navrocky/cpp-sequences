#include "key_containers.h"

#include <QBuffer>
#include <lib/core/class_logger.h>
#include <lib/core/context.h>
#include <lib/core/logger.h>

#include <lib/3rdparty/magic-enum/magic_enum.hpp>
#include <lib/3rdparty/quazip/quazip/quazip.h>
#include <lib/3rdparty/quazip/quazip/quazipfile.h>
#include <lib/auth/permissions_service.h>
#include <lib/auth/std_permissions.h>
#include <lib/core/exception.h>
#include <lib/core/std_tools.h>
#include <lib/core/types.h>
#include <lib/core/unreacheable.h>
#include <lib/crypto/blob_format_detector.h>
#include <lib/crypto/key_containers.h>
#include <lib/crypto/provider.h>

using namespace std;

// CLASS_LOGGER(KeyContainers::KeyContainers)

Q_DECLARE_METATYPE(std::optional<KeyContainers::KeyContainer>)

namespace KeyContainers {

bool operator==(const KeyContainer& k1, const KeyContainer& k2)
{
    return k1.id == k2.id && k1.name == k2.name && k1.alias == k2.alias && k1.userInfoId == k2.userInfoId
        && k1.createdAt == k2.createdAt && k1.group == k2.group && k1.metadata == k2.metadata
        && k1.twoFactorMode == k2.twoFactorMode;
}

void checkAccessToContainer(const ContextPtr& ctx, Auth::Permission::GroupSpecifier groupSpec, const KeyContainer& kc,
    const DB::ROTransactionPtr& tx, const UsersInfoRepositoryNNPtr& usersInfoRepository)
{
    switch (groupSpec) {
        case Auth::Permission::GroupSpecifier::ALL:
            // разрешено удалять контейнеры всех групп
            break;
        case Auth::Permission::GroupSpecifier::OWN_GROUP:
            // разрешено удалять контейнеры только своей группы
            if (!(ctx->userInfo->groups >> contains(kc.group)))
                throw Core::ForbiddenException("<c6085446> Cannot access container of another group");
            break;
        case Auth::Permission::GroupSpecifier::ONLY_OWN:
            // разрешено удалять только свои контейнеры
            if (!kc.userInfoId)
                throw Core::ForbiddenException("<4e6bcd7f> Cannot access someone else's container");
            auto userInfo = usersInfoRepository->findOne(ctx, tx, { .ids = { *kc.userInfoId } });
            if (!userInfo)
                throw Core::InternalErrorException("<cf8cc3fa>");

            if (ctx->userInfo->id != userInfo->externalId)
                throw Core::ForbiddenException("<89bdb546> Cannot access someone else's container");
            break;
    }
}

KeyContainersService::KeyContainersService(const Opts& opts)
    : opts(opts)
{
}

std::vector<KeyContainer> KeyContainersService::findAll(
    const ContextPtr& ctx, const KeyContainersFilter& filter, const Paging& paging)
{
    KeyContainersFilter finalFilter = filter;
    checkPermissionsForFind(ctx, finalFilter);
    return DB::runWithROTransaction(
        opts.dbConnection, [&](auto tx) { return opts.repository->findAll(ctx, tx, finalFilter, paging); });
}

PaginatedResult<KeyContainer> KeyContainersService::findAllAndCount(
    const ContextPtr& ctx, const KeyContainersFilter& filter, const Paging& paging)
{
    KeyContainersFilter finalFilter = filter;
    checkPermissionsForFind(ctx, finalFilter);
    return DB::runWithROTransaction(opts.dbConnection, [&](auto tx) {
        return PaginatedResult<KeyContainer> {
            .total = opts.repository->count(ctx, tx, finalFilter),
            .items = opts.repository->findAll(ctx, tx, finalFilter, paging),
        };
    });
}

std::optional<KeyContainer> KeyContainersService::findById(const ContextPtr& ctx, const Id& id)
{
    return getFromContextCache(ctx, "key_containers_by_id", id, [&] {
        KeyContainersFilter filter = { .ids = { id } };
        auto groupSpec = checkPermissionsForFind(ctx, filter);
        return DB::runWithROTransaction(opts.dbConnection, [&](auto tx) {
            auto kc = opts.repository->findAll(ctx, tx, filter, { .limit = 1 }) >> firstOrNull();
            if (kc)
                checkAccessToContainer(ctx, groupSpec, *kc, tx, opts.usersInfoRepository);
            return kc;
        });
    });
}

std::optional<KeyContainer> KeyContainersService::findByNameOrAliasOrId(
    const ContextPtr& ctx, const QString& nameOrAliasOrId)
{
    return getFromContextCache(ctx, "key_containers_by_name_or_alias_or_id", nameOrAliasOrId, [&] {
        return findAll(ctx,
                   KeyContainers::KeyContainersFilter {
                       .idOrNameOrAlias = nameOrAliasOrId,
                   },
                   {
                       .limit = 1,
                   })
            >> firstOrNull();
    });
}

NewKeyContainerFiles unpackZipFile(const QByteArray& ba)
{
    NewKeyContainerFiles result;
    auto mutableBa = ba;
    QBuffer buf(&mutableBa);
    QuaZip zip(&buf);
    if (!zip.open(QuaZip::mdUnzip))
        throw Core::IllegalArgumentException(QString("<dc8ea6e3> Cannot open ZIP archive: %1").arg(zip.getZipError()));

    for (bool more = zip.goToFirstFile(); more; more = zip.goToNextFile()) {
        auto fileName = zip.getCurrentFileName();
        bool isDir = fileName.endsWith("/");
        if (isDir)
            continue;
        QuaZipFile zipFile(&zip);
        if (!zipFile.open(QIODevice::ReadOnly))
            throw Core::InternalErrorException(
                QString("<8c69797a> Cannot read file from ZIP archive: %1").arg(fileName));
        auto body = zipFile.readAll();
        result.push_back({
            .name = fileName,
            .body = body,
        });
    }

    if (zip.getZipError() != UNZ_OK) {
        throw Core::InternalErrorException(
            QString("<54a8c7bf> Error during read ZIP archive: %1").arg(zip.getZipError()));
    }

    return result;
}

void unpackZipFiles(NewKeyContainerFiles& files)
{
    std::vector<NewKeyContainerFile> newFiles;
    for (const auto& f : files) {
        if (Crypto::BlobFormatDetector::detect(f.body) == Crypto::BlobFormatDetector::Format::ZIP) {
            auto unpackedFiles = unpackZipFile(f.body);
            newFiles.insert(newFiles.end(), unpackedFiles.begin(), unpackedFiles.end());
        } else {
            newFiles.push_back(f);
        }
    }
    files = newFiles;
}

Id KeyContainersService::upload(const ContextPtr& ctx, const NewKeyContainer& container)
{
    // check for permissions to add to group
    auto permGroups = opts.permissionsService->checkPermission(ctx, Auth::StdPermissions::CONTAINERS_UPLOAD);

    // use first group of user if group is not specified
    auto group = container.group;
    if (!group.has_value() && !ctx->userInfo->groups.empty()) {
        group = *ctx->userInfo->groups.begin();
    }

    // disallow upload to someone else's group
    if (group.has_value()) {
        switch (permGroups) {

            case Auth::Permission::GroupSpecifier::ALL:
                // allow
                break;
            case Auth::Permission::GroupSpecifier::ONLY_OWN:
            case Auth::Permission::GroupSpecifier::OWN_GROUP:
                if (!(ctx->userInfo->groups >> contains(group.value_or(QString()))))
                    throw Core::Exception(Core::StdError::Forbidden,
                        QString("<47afbcdf> Uploading to the group \"%1\" is not allowed").arg(group.value()));
                break;
        }
    }

    auto validatedContainer = container;
    unpackZipFiles(validatedContainer.files);

    // validate key container
    auto containerId = opts.idGenerator->generate();
    opts.containerFilesValidator->validate(createInternalCtx(ctx), containerId, validatedContainer);

    DB::runWithRWTransaction(opts.dbConnection, [&](auto tx) {
        // check for existing by name
        if (validatedContainer.name.has_value())
            checkExistingName(ctx, tx, validatedContainer.name.value(), group.value_or(QString()), Id());

        // check for existing by alias
        if (validatedContainer.alias.has_value())
            checkExistingAlias(ctx, tx, validatedContainer.alias.value(), group.value_or(QString()), Id());

        auto now = QDateTime::currentDateTime();

        auto userInfo = findOrCreateUserInfo(ctx, tx);

        KeyContainer c = {
            .id = containerId,
            .type = KeyContainers::KeyType::PERSISTENT,
            .name = validatedContainer.name.value_or(QString()),
            .alias = validatedContainer.alias.value_or(QString()),
            .pin = validatedContainer.pin.value_or(QString()),
            .userInfoId = userInfo.id,
            .createdAt = now,
            .updatedAt = now,
            .group = group.value_or(QString()),
            .metadata = validatedContainer.metadata,
        };

        opts.repository->save(ctx, tx, c);

        for (const auto& f : validatedContainer.files) {
            auto id = opts.idGenerator->generate();
            opts.filesRepository->save(ctx, tx,
                {
                    .id = id,
                    .name = f.name,
                    .keyContainerId = containerId,
                    .body = f.body,
                });
        }

        return containerId;
    });

    return containerId;
}

Id KeyContainersService::addRemovable(const ContextPtr& ctx, const NewRemovableContainer& container)
{
    // TODO: check permissions

    auto containerId = opts.idGenerator->generate();

    DB::runWithRWTransaction(opts.dbConnection, [&](auto tx) {
        // check for existing by name
        checkExistingName(ctx, tx, container.name, QString(), Id());

        // check for existing by alias
        checkExistingAlias(ctx, tx, container.alias.value_or(QString()), QString(), Id());

        auto now = QDateTime::currentDateTime();

        // auto userInfo = findOrCreateUserInfo(ctx, tx);

        KeyContainer c = {
            .id = containerId,
            .type = KeyContainers::KeyType::REMOVABLE,
            .name = container.name,
            .alias = container.alias.value_or(QString()),
            .pin = container.pin.value_or(QString()),
            // .userInfoId = userInfo.id,
            .createdAt = now,
            .updatedAt = now,
            .metadata = container.metadata,
        };

        opts.repository->save(ctx, tx, c);
    });

    return containerId;
}

template <typename T>
inline bool fieldHasValue(const std::optional<T>& opt)
{
    return opt.has_value();
}

inline bool fieldHasValue(const QVariant& opt) { return !opt.isNull(); }

template <typename T>
bool fieldHasValue(const T& opt);

template <typename T>
inline T fieldGetValue(const std::optional<T>& opt)
{
    return opt.value();
}

inline QVariant fieldGetValue(const QVariant& opt) { return opt; }

template <typename T>
bool fieldGetValue(const T& opt);

template <typename Dst, typename Src>
class OptionalFieldUpdater {
public:
    OptionalFieldUpdater(Dst& dst, const Src& src)
        : dst(dst)
        , src(src)
    {
    }

    template <typename DstFieldPtr, typename SrcFieldPtr>
    const OptionalFieldUpdater& update(DstFieldPtr dstField, SrcFieldPtr srcField) const
    {
        if (fieldHasValue(src.*srcField))
            dst.*dstField = fieldGetValue(src.*srcField);
        return *this;
    }

private:
    Dst& dst;
    const Src& src;
};

template <typename Dst, typename DstFieldPtr, typename Src, typename SrcFieldPtr>
void updateField(Dst& dst, DstFieldPtr dstField, const Src& src, SrcFieldPtr srcField)
{
    if ((src.*srcField).has_value())
        dst.*dstField = (src.*srcField).value();
}

void KeyContainersService::update(const ContextPtr& ctx, const Id& id, const UpdateContainer& container)
{
    // check for permissions to add to group
    auto groupSpec = opts.permissionsService->checkPermission(ctx, Auth::StdPermissions::CONTAINERS_UPDATE);

    // use first group of user if group is not specified
    auto group = container.group ? *container.group : QString();
    if (group.isEmpty() && !ctx->userInfo->groups.empty()) {
        group = *ctx->userInfo->groups.begin();
    }

    // disallow change container's group to someone else's group
    if (!group.isEmpty()) {
        switch (groupSpec) {
            case Auth::Permission::GroupSpecifier::ALL:
                // allow
                break;
            case Auth::Permission::GroupSpecifier::ONLY_OWN:
            case Auth::Permission::GroupSpecifier::OWN_GROUP:
                if (ctx->userInfo->groups.empty())
                    throw Core::Exception(Core::StdError::Forbidden,
                        QString("<298abda5> Change container group to \"%1\" is not allowed. The user is not a member "
                                "of any group")
                            .arg(group));
                if (!(ctx->userInfo->groups >> contains(group)))
                    throw Core::Exception(Core::StdError::Forbidden,
                        QString("<af1bfe9c> Change container group to \"%1\" is not allowed. User is not a member of "
                                "this group")
                            .arg(group));
                break;
        }
    }

    DB::runWithRWTransaction(opts.dbConnection, [&](auto tx) {
        if (container.name)
            checkExistingName(ctx, tx, *container.name, group, id);
        if (container.alias)
            checkExistingAlias(ctx, tx, *container.alias, group, id);

        optional<KeyContainer> kc
            = opts.repository->findAll(ctx, tx, { .ids = { id } }, { .limit = 1 }) >> firstOrNull();
        if (!kc)
            throw Core::NotFoundException(QString("<7364721c> Container not found by id: %1").arg(id));

        checkAccessToContainer(ctx, groupSpec, *kc, tx, opts.usersInfoRepository);

        if (kc->type == KeyType::REMOVABLE && container.name && *container.name != kc->name)
            throw Core::IllegalArgumentException("<d5c0aa76> Cannot update name for removable container");

        if (container.pin)
            opts.containerFilesValidator->validatePin(ctx, id, *container.pin);

        auto now = QDateTime::currentDateTime();
        KeyContainer c = *kc;
        OptionalFieldUpdater(c, container)
            .update(&KeyContainer::name, &UpdateContainer::name)
            .update(&KeyContainer::alias, &UpdateContainer::alias)
            .update(&KeyContainer::group, &UpdateContainer::group)
            .update(&KeyContainer::pin, &UpdateContainer::pin)
            .update(&KeyContainer::metadata, &UpdateContainer::metadata)
            .update(&KeyContainer::twoFactorMode, &UpdateContainer::twoFactorMode);
        c.updatedAt = now;
        opts.repository->save(ctx, tx, c);
    });
}

void KeyContainersService::deleteById(const ContextPtr& ctx, const Id& id)
{
    auto groupSpec = opts.permissionsService->checkPermission(ctx, Auth::StdPermissions::CONTAINERS_DELETE);
    std::optional<KeyContainer> kc;

    DB::runWithRWTransaction(opts.dbConnection, [&](const auto& tx) {
        kc = opts.repository->findAll(ctx, tx, KeyContainersFilter { .ids = { id } }, { .limit = 1 }) >> firstOrNull();
        if (!kc)
            throw Core::NotFoundException(QString("<5f878ff0> Key container not found by id: %1").arg(id));

        checkAccessToContainer(ctx, groupSpec, *kc, tx, opts.usersInfoRepository);

        opts.repository->remove(ctx, tx, id);
    });

    opts.containerFilesValidator->remove(ctx, *kc);
}

UserInfo KeyContainersService::findOrCreateUserInfo(const ContextPtr& ctx, const DB::RWTransactionPtr& tx)
{
    if (!ctx->userInfo.has_value())
        throw Core::AuthorizationNeededException("<239dae4f>");
    if (ctx->userInfo->login.isEmpty())
        throw Core::IllegalArgumentException("<0de7ddf6> Current user does not have name");
    if (ctx->userInfo->id.isEmpty())
        throw Core::IllegalArgumentException("<324c657c> Current user does not have external id");

    auto foundUserInfo = opts.usersInfoRepository->findOne(ctx, tx,
        UsersInfoFilter {
            .externalId = ctx->userInfo->id,
            .name = ctx->userInfo->login,
            .email = ctx->userInfo->email,
        });
    if (foundUserInfo.has_value())
        return *foundUserInfo;

    auto id = opts.idGenerator->generate();

    UserInfo userInfo = {
        .id = id,
        .externalId = ctx->userInfo->id,
        .name = ctx->userInfo->login,
        .email = ctx->userInfo->email,
        .createdAt = QDateTime::currentDateTime(),
        .groups = ctx->userInfo->groups,
        .roles = ctx->userInfo->roles,
    };
    opts.usersInfoRepository->save(ctx, tx, userInfo);
    return userInfo;
}

Auth::Permission::GroupSpecifier KeyContainersService::checkPermissionsForFind(
    const ContextPtr& ctx, KeyContainersFilter& filter)
{
    if (ctx->internalCall)
        return Auth::Permission::GroupSpecifier::ALL;
    auto spec = opts.permissionsService->checkPermission(ctx, Auth::StdPermissions::CONTAINERS_READ);
    switch (spec) {
        case Auth::Permission::GroupSpecifier::ALL:
            // allow all containers
            break;
        case Auth::Permission::GroupSpecifier::OWN_GROUP:
            // only allow containers of your own group
            if (filter.groups.empty())
                filter.groups = ctx->userInfo->groups;
            else
                filter.groups &= ctx->userInfo->groups;

            // if no groups provided in filter or from user profile, filter only own containers
            if (filter.groups.empty()) {
                filter.ownerExternalId = ctx->userInfo->id;
            }
            break;
        case Auth::Permission::GroupSpecifier::ONLY_OWN:
            // only allow your own containers
            filter.groups.clear();
            filter.ownerExternalId = ctx->userInfo->id;
            break;
    }
    return spec;
}

// check for existing by name
void KeyContainersService::checkExistingName(
    const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const QString& name, const QString& group, const Id& skipId)
{
    auto items
        = opts.repository->findAll(ctx, tx, KeyContainersFilter { .idOrNameOrAlias = name, .groups = { group } }, {})
        >> filterToVector<KeyContainer>([&](const auto& kc) { return kc.id != skipId; });
    if (!items.empty())
        throw Core::AlreadyExistsException(
            QString("<deaa2455> Container with name \"%1\" conflicting with existing").arg(name));
}

void KeyContainersService::checkExistingAlias(
    const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const QString& alias, const QString& group, const Id& skipId)
{
    auto items
        = opts.repository->findAll(ctx, tx, KeyContainersFilter { .idOrNameOrAlias = alias, .groups = { group } }, {})
        >> filterToVector<KeyContainer>([&](const auto& kc) { return kc.id != skipId; });
    if (!items.empty())
        throw Core::AlreadyExistsException(
            QString("<244ebd8b> Container with alias \"%1\" conflicting with existing").arg(alias));
}

bool operator==(const KeyContainerFile& kcf1, const KeyContainerFile& kcf2)
{
    return kcf1.id == kcf2.id && kcf1.name == kcf2.name && kcf1.keyContainerId == kcf2.keyContainerId
        && kcf1.body == kcf2.body;
}

CryptoProvider::~CryptoProvider() { }

KeyType keyTypeFromStr(const QString& s)
{
    if (s == "PERSISTENT")
        return KeyType::PERSISTENT;
    if (s == "REMOVABLE")
        return KeyType::REMOVABLE;
    throw Core::IllegalArgumentException(QString("<0e25b186> Unknown key type: %1").arg(s));
}

QString keyTypeToStr(KeyType t)
{
    switch (t) {
        case KeyType::PERSISTENT:
            return "PERSISTENT";
        case KeyType::REMOVABLE:
            return "REMOVABLE";
    }
    std::unreachable();
}

TwoFactor::UsageMode twoFactorModeFromStr(const QString& s)
{
    auto v = magic_enum::enum_cast<TwoFactor::UsageMode>(s.toUpper().toStdString());
    if (v)
        return *v;
    else {
        auto possibleValues = magic_enum::enum_values<TwoFactor::UsageMode>()
            >> mapToVector([](TwoFactor::UsageMode v) {
                  auto s = magic_enum::enum_name(v);
                  return QString::fromUtf8(s.data(), s.size());
              })
            >> joinToString(", ");
        throw Core::IllegalArgumentException(
            QString("<741ed658> Invalid two factor mode: %1. Possible values: %2").arg(s, possibleValues));
    }
}

QString twoFactorModeToStr(TwoFactor::UsageMode mode)
{
    auto s = magic_enum::enum_name(mode);
    return QString::fromUtf8(s.data(), s.size());
}
}

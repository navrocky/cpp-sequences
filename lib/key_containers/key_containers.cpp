#include "key_containers.h"

#include <QBuffer>

#include <lib/3rdparty/quazip/quazip/quazip.h>
#include <lib/3rdparty/quazip/quazip/quazipfile.h>
#include <lib/auth/permissions_service.h>
#include <lib/auth/std_permissions.h>
#include <lib/core/exception.h>
#include <lib/core/std_tools.h>
#include <lib/core/types.h>
#include <lib/crypto/blob_format_detector.h>
#include <lib/crypto/key_containers.h>
#include <lib/crypto/provider.h>

using namespace std;

namespace KeyContainers {

bool operator==(const KeyContainer& k1, const KeyContainer& k2)
{
    return k1.id == k2.id && k1.name == k2.name && k1.alias == k2.alias && k1.userInfoId == k2.userInfoId
        && k1.createdAt == k2.createdAt && k1.group == k2.group && k1.metadata == k2.metadata;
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
        opts.dbConnection, [&](auto tx) { return opts.repository->findAll(tx, finalFilter, paging); });
}

PaginatedResult<KeyContainer> KeyContainersService::findAllAndCount(
    const ContextPtr& ctx, const KeyContainersFilter& filter, const Paging& paging)
{
    KeyContainersFilter finalFilter = filter;
    checkPermissionsForFind(ctx, finalFilter);
    return DB::runWithROTransaction(opts.dbConnection, [&](auto tx) {
        return PaginatedResult<KeyContainer> {
            .total = opts.repository->count(tx, finalFilter),
            .items = opts.repository->findAll(tx, finalFilter, paging),
        };
    });
}

std::optional<KeyContainer> KeyContainersService::findById(const ContextPtr& ctx, const Id& id)
{
    KeyContainersFilter filter = { .ids = { id } };
    checkPermissionsForFind(ctx, filter);
    return DB::runWithROTransaction(opts.dbConnection, [&](auto tx) {
        auto l = opts.repository->findAll(tx, filter, { .limit = 1 });
        return l >> firstOrNull();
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
    if (group.isEmpty() && !ctx->userInfo->groups.empty()) {
        group = *ctx->userInfo->groups.begin();
    }

    // disallow upload to someone else's group
    if (!group.isEmpty()) {
        switch (permGroups) {

            case Auth::Permission::GroupSpecifier::ALL:
                // allow
                break;
            case Auth::Permission::GroupSpecifier::ONLY_OWN:
            case Auth::Permission::GroupSpecifier::OWN_GROUP:
                if (!(ctx->userInfo->groups >> contains(group)))
                    throw Core::Exception(Core::StdError::Forbidden,
                        QString("<47afbcdf> Uploading to the group \"%1\" is not allowed").arg(group));
                break;
        }
    }

    auto validatedContainer = container;
    unpackZipFiles(validatedContainer.files);

    // validate key container
    auto containerId = opts.idGenerator->generate();
    opts.containerFilesValidator->validate(ctx, containerId, validatedContainer);

    return DB::runWithRWTransaction(opts.dbConnection, [&](auto tx) {
        // check for existing by name
        if (!opts.repository
                 ->findAll(tx, KeyContainersFilter { .idOrNameOrAlias = validatedContainer.name, .groups = { group } },
                     { .limit = 1 })
                 .empty())
            throw Core::AlreadyExistsException(
                QString("<e4f460a4> Container with name \"%1\" conflicting with existing")
                    .arg(validatedContainer.name));

        // check for existing by alias
        if (!validatedContainer.alias.isEmpty()
            && !opts.repository
                    ->findAll(tx,
                        KeyContainersFilter { .idOrNameOrAlias = validatedContainer.alias, .groups = { group } },
                        { .limit = 1 })
                    .empty())
            throw Core::AlreadyExistsException(
                QString("<16d8b399> Container with alias \"%1\" conflicting with existing")
                    .arg(validatedContainer.name));

        auto now = QDateTime::currentDateTime();

        auto userInfo = findOrCreateUserInfo(ctx, tx);

        KeyContainer c = {
            .id = containerId,
            .name = validatedContainer.name,
            .alias = validatedContainer.alias,
            .pin = validatedContainer.pin,
            .userInfoId = userInfo.id,
            .createdAt = now,
            .group = group,
            .metadata = validatedContainer.metadata,
        };

        opts.repository->save(tx, c);

        for (const auto& f : validatedContainer.files) {
            auto id = opts.idGenerator->generate();
            opts.filesRepository->save(tx,
                {
                    .id = id,
                    .name = f.name,
                    .keyContainerId = containerId,
                    .body = f.body,
                });
        }

        return containerId;
    });
}

void KeyContainersService::deleteById(const ContextPtr& ctx, const Id& id)
{
    auto groupSpec = opts.permissionsService->checkPermission(ctx, Auth::StdPermissions::CONTAINERS_DELETE);
    std::optional<KeyContainer> kc;

    DB::runWithRWTransaction(opts.dbConnection, [&](const auto& tx) {
        kc = opts.repository->findAll(tx, KeyContainersFilter { .ids = { id } }, { .limit = 1 }) >> firstOrNull();
        if (!kc)
            throw Core::NotFoundException(QString("<5f878ff0> Key container not found by id: %1").arg(id));

        switch (groupSpec) {
            case Auth::Permission::GroupSpecifier::ALL:
                // разрешено удалять контейнеры всех групп
                break;
            case Auth::Permission::GroupSpecifier::OWN_GROUP:
                // разрешено удалять контейнеры только своей группы
                if (!(ctx->userInfo->groups >> contains(kc->group)))
                    throw Core::ForbiddenException("<c6085446> Cannot delete container of another group");
                break;
            case Auth::Permission::GroupSpecifier::ONLY_OWN:
                // разрешено удалять только свои контейнеры
                auto userInfo = opts.usersInfoRepository->findOne(tx, { .ids = { kc->userInfoId } });
                if (!userInfo)
                    throw Core::InternalErrorException("<cf8cc3fa>");

                if (ctx->userInfo->id != userInfo->externalId)
                    throw Core::ForbiddenException("<89bdb546> Cannot delete someone else's container");
                break;
        }

        opts.repository->remove(tx, id);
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

    auto foundUserInfo = opts.usersInfoRepository->findOne(tx,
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
    opts.usersInfoRepository->save(tx, userInfo);
    return userInfo;
}

void KeyContainersService::checkPermissionsForFind(const ContextPtr& ctx, KeyContainersFilter& filter)
{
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
            break;
        case Auth::Permission::GroupSpecifier::ONLY_OWN:
            // only allow your own containers
            filter.groups.clear();
            filter.ownerExternalId = ctx->userInfo->id;
            break;
    }
}

bool operator==(const KeyContainerFile& kcf1, const KeyContainerFile& kcf2)
{
    return kcf1.id == kcf2.id && kcf1.name == kcf2.name && kcf1.keyContainerId == kcf2.keyContainerId
        && kcf1.body == kcf2.body;
}

CryptoProvider::~CryptoProvider() { }

}

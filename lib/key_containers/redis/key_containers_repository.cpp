#include "key_containers_repository.h"

#include <QJsonDocument>

#include <lib/core/exception.h>
#include <lib/core/std_tools.h>
#include <lib/db/redis/connection.h>
#include <lib/db/redis/executor.h>
#include <lib/db/redis/tools.h>

using namespace std;
using namespace DB::Redis;
using namespace Core;

namespace KeyContainers {
namespace Redis {

namespace {

static const char* COLLECTION_NAME = "key_containers";

static const char* FIELD_ID = "id";
static const char* FIELD_NAME = "name";
static const char* FIELD_ALIAS = "alias";
static const char* FIELD_PIN = "pin";
static const char* FIELD_USER_INFO_ID = "user_info_id";
static const char* FIELD_CREATED_AT = "created_at";
static const char* FIELD_GROUP = "group";
static const char* FIELD_METADATA = "metadata";
static const char* FIELD_TWO_FACTOR_MODE = "two_factor_mode";

static const char* INDEX_FIELD_OWNER_EXTERNAL_ID = "owner_external_id";

CommandPtr cmdGetKeyContainer(const Id& id)
{
    return cmdGetEntity(COLLECTION_NAME, id,
        { FIELD_ID, FIELD_NAME, FIELD_ALIAS, FIELD_PIN, FIELD_USER_INFO_ID, FIELD_CREATED_AT, FIELD_GROUP,
            FIELD_METADATA, FIELD_TWO_FACTOR_MODE });
}

optional<KeyContainer> rowToKeyContainer(const QVariant& row)
{
    auto r = row >> as<QVariantList>();

    auto idVar = r[0];
    if (!idVar.isValid())
        return nullopt;

    auto metadataStr = r[7] >> as<QString>();
    auto metadata = !metadataStr.isEmpty() ? QJsonDocument::fromJson(metadataStr.toUtf8()).toVariant() : QVariant();
    auto userInfoId = r[4] >> as<QString>();

    auto twoFactorStr = r[8].isNull() ? QString() : (r[8] >> as<QString>());
    auto twoFactorMode
        = !twoFactorStr.isEmpty() ? KeyContainers::twoFactorModeFromStr(twoFactorStr) : TwoFactor::UsageMode::DEFAULT;

    return KeyContainer {
        .id = idVar >> as<QString>(),
        .name = r[1] >> as<QString>(),
        .alias = r[2] >> as<QString>(),
        .pin = r[3] >> as<QString>(),
        .userInfoId = !userInfoId.isEmpty() ? std::optional(userInfoId) : std::nullopt,
        .createdAt = QDateTime::fromString((r[5] >> as<QString>()), Qt::ISODate),
        .group = r[6] >> as<QString>(),
        .metadata = metadata,
        .twoFactorMode = twoFactorMode,
    };
}

QString getOwnerExternalId(const ContextPtr& ctx, const DB::RWTransactionPtr& tx,
    const KeyContainers::UsersInfoRepositoryPtr& userInfoRepository, const Id& userInfoId)
{
    auto user = userInfoRepository->findOne(ctx, tx, { .ids = { userInfoId } });
    return user ? user->externalId : QString();
}

void addRemoveCommands(const ContextPtr& ctx, const DB::RWTransactionPtr& tx,
    const KeyContainers::UsersInfoRepositoryPtr& userInfoRepository, const Id& id, vector<CommandPtr>& commands)
{
    auto executor = Connection::getExecutor(tx);
    auto c = rowToKeyContainer(executor->execCommand(ctx, cmdGetKeyContainer(id)).checkForError().getValue());
    if (!c)
        return;

    auto ownerExternalId = c->userInfoId ? getOwnerExternalId(ctx, tx, userInfoRepository, *c->userInfoId) : QString();

    commands.push_back(cmdDeleteEntity(COLLECTION_NAME, id));
    commands.push_back(cmdRemoveFromIndex(COLLECTION_NAME, id, FIELD_NAME, c->name));
    commands.push_back(cmdRemoveFromIndex(COLLECTION_NAME, id, FIELD_ALIAS, c->alias));
    commands.push_back(cmdRemoveFromIndex(COLLECTION_NAME, id, FIELD_GROUP, c->group));
    commands.push_back(cmdRemoveFromIndex(COLLECTION_NAME, id, INDEX_FIELD_OWNER_EXTERNAL_ID, ownerExternalId));
}

std::vector<Id> getFilterIds(
    const ContextPtr& ctx, const ExecutorPtr& executor, const KeyContainersFilter& filter, const Paging& paging = {})
{

    optional<IdSet> ids;
    if (!filter.ids.empty()) {
        ids = filterExistingIds(ctx, executor, COLLECTION_NAME, filter.ids);
    }
    if (!filter.idOrNameOrAlias.isEmpty()) {
        IdSet idIds = filterExistingIds(ctx, executor, COLLECTION_NAME, { filter.idOrNameOrAlias });

        optional<IdSet> nameIds;
        intersectIdsByIndexValue(ctx, executor, nameIds, COLLECTION_NAME, FIELD_NAME, filter.idOrNameOrAlias);

        optional<IdSet> aliasIds;
        intersectIdsByIndexValue(ctx, executor, aliasIds, COLLECTION_NAME, FIELD_ALIAS, filter.idOrNameOrAlias);

        if (nameIds)
            idIds |= *nameIds;
        if (aliasIds)
            idIds |= *aliasIds;

        intersectIds(ids, idIds);
    }
    if (!filter.name.isEmpty())
        intersectIdsByIndexValue(ctx, executor, ids, COLLECTION_NAME, FIELD_NAME, filter.name);
    if (!filter.alias.isEmpty())
        intersectIdsByIndexValue(ctx, executor, ids, COLLECTION_NAME, FIELD_ALIAS, filter.alias);
    if (!filter.groups.empty()) {
        IdSet groupsIds;
        for (const auto& group : filter.groups) {
            optional<IdSet> groupIds;
            intersectIdsByIndexValue(ctx, executor, groupIds, COLLECTION_NAME, FIELD_GROUP, group);
            if (groupIds)
                groupsIds |= *groupIds;
        }
        intersectIds(ids, groupsIds);
    }
    if (!filter.ownerExternalId.isEmpty())
        intersectIdsByIndexValue(
            ctx, executor, ids, COLLECTION_NAME, INDEX_FIELD_OWNER_EXTERNAL_ID, filter.ownerExternalId);

    if (ids) {
        return getPage(*ids >> toVector(), paging);
    } else {
        return loadEntitiesIds(ctx, executor, COLLECTION_NAME, &cmdGetKeyContainer, paging);
    }
}

}

KeyContainersRepository::KeyContainersRepository(const KeyContainers::UsersInfoRepositoryPtr& userInfoRepository,
    const KeyContainers::KeyContainerFilesRepositoryPtr& filesRepository)
    : userInfoRepository(userInfoRepository)
    , filesRepository(filesRepository)
{
}

size_t KeyContainersRepository::count(
    const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const KeyContainersFilter& filter)
{
    auto executor = Connection::getExecutor(tx);
    return getFilterIds(ctx, executor, filter).size();
}

std::vector<KeyContainer> KeyContainersRepository::findAll(const ContextPtr& ctx, const DB::ROTransactionPtr& tx,
    const KeyContainers::KeyContainersFilter& filter, const Paging& paging)
{
    auto executor = Connection::getExecutor(tx);
    auto ids = getFilterIds(ctx, executor, filter, paging);
    return loadEntitiesByIds<KeyContainer>(ctx, executor, &cmdGetKeyContainer, &rowToKeyContainer, ids);
}

void KeyContainersRepository::save(
    const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const KeyContainers::KeyContainer& c)
{
    auto executor = Connection::getExecutor(tx);

    auto id = c.id.toStdString();
    auto name = c.name.toStdString();
    auto alias = c.alias.toStdString();
    auto pin = c.pin.toStdString();
    auto userInfoId = c.userInfoId ? c.userInfoId->toStdString() : std::string();
    auto createdAt = c.createdAt.toString(Qt::ISODate).toStdString();
    auto group = c.group.toStdString();
    auto metadata = c.metadata.isValid()
        ? std::string()
        : QString::fromUtf8(QJsonDocument::fromVariant(c.metadata).toJson(QJsonDocument::Compact)).toStdString();
    auto twoFactorMode = KeyContainers::twoFactorModeToStr(c.twoFactorMode).toStdString();

    auto user = c.userInfoId ? userInfoRepository->findById(ctx, tx, *c.userInfoId) : std::nullopt;
    auto ownerExternalId = (user ? user->externalId : QString()).toStdString();

    auto key = createEntityKey(COLLECTION_NAME, c.id);

    vector<CommandPtr> commands;
    addRemoveCommands(ctx, tx, userInfoRepository, c.id, commands);

    commands.push_back(cmd("HSET %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s", key.c_str(), FIELD_ID,
        id.c_str(), FIELD_NAME, name.c_str(), FIELD_ALIAS, alias.c_str(), FIELD_PIN, pin.c_str(), FIELD_USER_INFO_ID,
        userInfoId.c_str(), FIELD_CREATED_AT, createdAt.c_str(), FIELD_GROUP, group.c_str(), FIELD_METADATA,
        metadata.c_str(), FIELD_TWO_FACTOR_MODE, twoFactorMode.c_str()));
    commands.push_back(cmdAddToIndex(COLLECTION_NAME, c.id, FIELD_NAME, c.name));
    commands.push_back(cmdAddToIndex(COLLECTION_NAME, c.id, FIELD_ALIAS, c.alias));
    commands.push_back(cmdAddToIndex(COLLECTION_NAME, c.id, FIELD_GROUP, c.group));
    commands.push_back(
        cmdAddToIndex(COLLECTION_NAME, c.id, INDEX_FIELD_OWNER_EXTERNAL_ID, QString::fromStdString(ownerExternalId)));

    executor->execCommandsAndCheckForError(ctx, commands);
}

void KeyContainersRepository::remove(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const Id& id)
{
    vector<CommandPtr> commands;
    addRemoveCommands(ctx, tx, userInfoRepository, id, commands);
    if (commands.empty())
        return;
    auto executor = Connection::getExecutor(tx);
    filesRepository->deleteByContainerId(ctx, tx, id);

    executor->execCommandsAndCheckForError(ctx, commands);
}

}
}

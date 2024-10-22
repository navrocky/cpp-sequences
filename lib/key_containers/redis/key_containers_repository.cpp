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

static const char* INDEX_FIELD_OWNER_EXTERNAL_ID = "owner_external_id";

CommandPtr cmdGetKeyContainer(const Id& id)
{
    return cmdGetEntity(COLLECTION_NAME, id,
        { FIELD_ID, FIELD_NAME, FIELD_ALIAS, FIELD_PIN, FIELD_USER_INFO_ID, FIELD_CREATED_AT, FIELD_GROUP,
            FIELD_METADATA });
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

    return KeyContainer {
        .id = idVar >> as<QString>(),
        .name = r[1] >> as<QString>(),
        .alias = r[2] >> as<QString>(),
        .pin = r[3] >> as<QString>(),
        .userInfoId = !userInfoId.isEmpty() ? std::optional(userInfoId) : std::nullopt,
        .createdAt = QDateTime::fromString((r[5] >> as<QString>()), Qt::ISODate),
        .group = r[6] >> as<QString>(),
        .metadata = metadata,
    };
}

QString getOwnerExternalId(const DB::RWTransactionPtr& tx,
    const KeyContainers::UsersInfoRepositoryPtr& userInfoRepository, const Id& userInfoId)
{
    auto user = userInfoRepository->findOne(tx, { .ids = { userInfoId } });
    return user ? user->externalId : QString();
}

void addRemoveCommands(const DB::RWTransactionPtr& tx, const KeyContainers::UsersInfoRepositoryPtr& userInfoRepository,
    const Id& id, vector<CommandPtr>& commands)
{
    auto executor = Connection::getExecutor(tx);
    auto c = rowToKeyContainer(executor->execCommand(cmdGetKeyContainer(id)).checkForError().getValue());
    if (!c)
        return;

    auto ownerExternalId = c->userInfoId ? getOwnerExternalId(tx, userInfoRepository, *c->userInfoId) : QString();

    commands.push_back(cmdDeleteEntity(COLLECTION_NAME, id));
    commands.push_back(cmdRemoveFromIndex(COLLECTION_NAME, id, FIELD_NAME, c->name));
    commands.push_back(cmdRemoveFromIndex(COLLECTION_NAME, id, FIELD_ALIAS, c->alias));
    commands.push_back(cmdRemoveFromIndex(COLLECTION_NAME, id, FIELD_GROUP, c->group));
    commands.push_back(cmdRemoveFromIndex(COLLECTION_NAME, id, INDEX_FIELD_OWNER_EXTERNAL_ID, ownerExternalId));
}

std::vector<Id> getFilterIds(const ExecutorPtr& executor, const KeyContainersFilter& filter, const Paging& paging = {})
{

    optional<IdSet> ids;
    if (!filter.ids.empty()) {
        ids = filterExistingIds(executor, COLLECTION_NAME, filter.ids);
    }
    if (!filter.idOrNameOrAlias.isEmpty()) {
        IdSet idIds = filterExistingIds(executor, COLLECTION_NAME, { filter.idOrNameOrAlias });

        optional<IdSet> nameIds;
        joinIdsByIndexValue(executor, nameIds, COLLECTION_NAME, FIELD_NAME, filter.idOrNameOrAlias);

        optional<IdSet> aliasIds;
        joinIdsByIndexValue(executor, aliasIds, COLLECTION_NAME, FIELD_ALIAS, filter.idOrNameOrAlias);

        if (nameIds)
            idIds |= (*nameIds);
        if (aliasIds)
            idIds |= *aliasIds;

        joinIds(ids, idIds);
    }
    if (!filter.name.isEmpty())
        joinIdsByIndexValue(executor, ids, COLLECTION_NAME, FIELD_NAME, filter.name);
    if (!filter.alias.isEmpty())
        joinIdsByIndexValue(executor, ids, COLLECTION_NAME, FIELD_ALIAS, filter.alias);
    if (!filter.groups.empty()) {
        for (const auto& group : filter.groups) {
            joinIdsByIndexValue(executor, ids, COLLECTION_NAME, FIELD_GROUP, group);
        }
    }
    if (!filter.ownerExternalId.isEmpty())
        joinIdsByIndexValue(executor, ids, COLLECTION_NAME, INDEX_FIELD_OWNER_EXTERNAL_ID, filter.ownerExternalId);

    if (ids) {
        return getPage(*ids >> toVector(), paging);
    } else {
        return loadEntitiesIds(executor, COLLECTION_NAME, &cmdGetKeyContainer, paging);
    }
}

}

KeyContainersRepository::KeyContainersRepository(const KeyContainers::UsersInfoRepositoryPtr& userInfoRepository,
    const KeyContainers::KeyContainerFilesRepositoryPtr& filesRepository)
    : userInfoRepository(userInfoRepository)
    , filesRepository(filesRepository)
{
}

size_t KeyContainersRepository::count(const DB::ROTransactionPtr& tx, const KeyContainersFilter& filter)
{
    auto executor = Connection::getExecutor(tx);
    return getFilterIds(executor, filter).size();
}

std::vector<KeyContainer> KeyContainersRepository::findAll(
    const DB::ROTransactionPtr& tx, const KeyContainers::KeyContainersFilter& filter, const Paging& paging)
{
    auto executor = Connection::getExecutor(tx);
    auto ids = getFilterIds(executor, filter, paging);
    return loadEntitiesByIds<KeyContainer>(executor, &cmdGetKeyContainer, &rowToKeyContainer, ids);
}

void KeyContainersRepository::save(const DB::RWTransactionPtr& tx, const KeyContainers::KeyContainer& c)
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

    auto user = c.userInfoId ? userInfoRepository->findById(tx, *c.userInfoId) : std::nullopt;
    auto ownerExternalId = (user ? user->externalId : QString()).toStdString();

    auto key = createEntityKey(COLLECTION_NAME, c.id);

    vector<CommandPtr> commands;
    addRemoveCommands(tx, userInfoRepository, c.id, commands);

    commands.push_back(
        cmd("HSET %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s", key.c_str(), FIELD_ID, id.c_str(), FIELD_NAME,
            name.c_str(), FIELD_ALIAS, alias.c_str(), FIELD_PIN, pin.c_str(), FIELD_USER_INFO_ID, userInfoId.c_str(),
            FIELD_CREATED_AT, createdAt.c_str(), FIELD_GROUP, group.c_str(), FIELD_METADATA, metadata.c_str()));
    commands.push_back(cmdAddToIndex(COLLECTION_NAME, c.id, FIELD_NAME, c.name));
    commands.push_back(cmdAddToIndex(COLLECTION_NAME, c.id, FIELD_ALIAS, c.alias));
    commands.push_back(cmdAddToIndex(COLLECTION_NAME, c.id, FIELD_GROUP, c.group));
    commands.push_back(
        cmdAddToIndex(COLLECTION_NAME, c.id, INDEX_FIELD_OWNER_EXTERNAL_ID, QString::fromStdString(ownerExternalId)));

    executor->execCommandsAndCheckForError(commands);
}

void KeyContainersRepository::remove(const DB::RWTransactionPtr& tx, const Id& id)
{
    vector<CommandPtr> commands;
    addRemoveCommands(tx, userInfoRepository, id, commands);
    if (commands.empty())
        return;
    auto executor = Connection::getExecutor(tx);
    filesRepository->deleteByContainerId(tx, id);

    executor->execCommandsAndCheckForError(commands);
}

}
}

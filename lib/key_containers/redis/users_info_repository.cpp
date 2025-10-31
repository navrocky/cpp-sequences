#include "users_info_repository.h"

#include <lib/core/std_tools.h>
#include <lib/core/variant_tools.h>
#include <lib/db/redis/connection.h>
#include <lib/db/redis/executor.h>
#include <lib/db/redis/tools.h>

using namespace std;
using namespace DB::Redis;
using namespace Core;

namespace KeyContainers {
namespace Redis {

namespace {

static const char* COLLECTION_NAME = "users_info";

static const char* FIELD_ID = "id";
static const char* FIELD_EXTERNAL_ID = "external_id";
static const char* FIELD_NAME = "name";
static const char* FIELD_EMAIL = "email";
static const char* FIELD_CREATED_AT = "created_at";
static const char* FIELD_GROUPS = "groups";
static const char* FIELD_ROLES = "roles";

CommandPtr cmdGetUserInfo(const Id& id)
{
    return cmdGetEntity(COLLECTION_NAME, id,
        { FIELD_ID, FIELD_EXTERNAL_ID, FIELD_NAME, FIELD_EMAIL, FIELD_CREATED_AT, FIELD_GROUPS, FIELD_ROLES });
}

optional<UserInfo> rowToUserInfo(const QVariant& row)
{
    auto r = row >> as<QVariantList>();

    auto idVar = r[0];
    if (!idVar.isValid())
        return nullopt;

    return UserInfo {
        .id = idVar >> as<QString>(),
        .externalId = r[1] >> as<QString>(),
        .name = r[2] >> as<QString>(),
        .email = r[3] >> as<QString>(),
        .createdAt = QDateTime::fromString((r[4] >> as<QString>()), Qt::ISODate),
        .groups = (r[5] >> as<QString>()).split(",") >> toSet(),
        .roles = (r[6] >> as<QString>()).split(",") >> toSet(),
    };
}

}

std::optional<UserInfo> UsersInfoRepository::findById(
    const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const Id& id)
{
    auto executor = Connection::getExecutor(tx);
    return loadEntitiesByIds<UserInfo>(ctx, executor, &cmdGetUserInfo, &rowToUserInfo, { id }) >> firstOrNull();
}

std::optional<UserInfo> UsersInfoRepository::findOne(
    const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const UsersInfoFilter& filter)
{
    auto executor = Connection::getExecutor(tx);

    optional<IdSet> idsToSelect = nullopt;

    if (!filter.ids.empty()) {
        auto ids = filterExistingIds(ctx, executor, COLLECTION_NAME, filter.ids);
        intersectIds(idsToSelect, ids);
    }

    if (!filter.externalId.isEmpty())
        intersectIdsByIndexValue(ctx, executor, idsToSelect, COLLECTION_NAME, FIELD_EXTERNAL_ID, filter.externalId);

    if (!filter.name.isEmpty())
        intersectIdsByIndexValue(ctx, executor, idsToSelect, COLLECTION_NAME, FIELD_NAME, filter.name);

    if (!filter.email.isEmpty())
        intersectIdsByIndexValue(ctx, executor, idsToSelect, COLLECTION_NAME, FIELD_EMAIL, filter.email);

    return loadEntities<UserInfo>(
               ctx, executor, COLLECTION_NAME, &cmdGetUserInfo, &rowToUserInfo, idsToSelect, Paging { .limit = 1 })
        >> firstOrNull();
}

void UsersInfoRepository::save(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const UserInfo& info)
{
    auto executor = Connection::getExecutor(tx);

    auto id = info.id.toStdString();
    auto externalId = info.externalId.toStdString();
    auto name = info.name.toStdString();
    auto email = info.email.toStdString();
    auto createdAt = info.createdAt.toString(Qt::ISODate).toStdString();
    auto groups = (info.groups >> joinToString(",")).toStdString();
    auto roles = (info.roles >> joinToString(",")).toStdString();

    auto key = createEntityKey(COLLECTION_NAME, info.id);

    vector<CommandPtr> commands;

    auto oldInfo = rowToUserInfo(executor->execCommand(ctx, cmdGetUserInfo(info.id)).checkForError().getValue());
    if (oldInfo) {
        commands.push_back(cmdRemoveFromIndex(COLLECTION_NAME, info.id, FIELD_EXTERNAL_ID, oldInfo->externalId));
        commands.push_back(cmdRemoveFromIndex(COLLECTION_NAME, info.id, FIELD_NAME, oldInfo->name));
        commands.push_back(cmdRemoveFromIndex(COLLECTION_NAME, info.id, FIELD_EMAIL, oldInfo->email));
        commands.push_back(cmdDeleteEntity(COLLECTION_NAME, info.id));
    }

    commands.push_back(cmd("HSET %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s", key.c_str(), FIELD_ID, id.c_str(),
        FIELD_EXTERNAL_ID, externalId.c_str(), FIELD_NAME, name.c_str(), FIELD_EMAIL, email.c_str(), FIELD_CREATED_AT,
        createdAt.c_str(), FIELD_GROUPS, groups.c_str(), FIELD_ROLES, roles.c_str()));

    commands.push_back(cmdAddToIndex(COLLECTION_NAME, info.id, FIELD_EXTERNAL_ID, info.externalId));
    commands.push_back(cmdAddToIndex(COLLECTION_NAME, info.id, FIELD_NAME, info.name));
    commands.push_back(cmdAddToIndex(COLLECTION_NAME, info.id, FIELD_EMAIL, info.email));

    executor->execCommandsAndCheckForError(ctx, commands);
}

}
}

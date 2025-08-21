#include "user_mapping_repository.h"

#include <lib/db/redis/connection.h>
#include <lib/db/redis/tools.h>

using namespace std;
using namespace DB::Redis;
using namespace Core;

namespace TwoFactor {
namespace Kontur {
namespace Redis {

namespace {
static const char* COLLECTION_NAME = "2fa_kontur_user_mapping";

static const char* FIELD_KONTUR_USER_ID = "kontur_user_id";

optional<Id> rowToKonturUserId(const QVariant& v)
{
    auto r = v >> as<QList<QVariant>>();
    auto idVar = r[0];
    if (!idVar.isValid())
        return nullopt;
    return idVar >> as<Id>();
}

CommandPtr cmdGetKonturUserId(const Id& id) { return cmdGetEntity(COLLECTION_NAME, id, { FIELD_KONTUR_USER_ID }); }

void addRemoveCommands(const DB::RWTransactionPtr& tx, const Id& localUserId, vector<CommandPtr>& commands)
{
    commands.push_back(cmdDeleteEntity(COLLECTION_NAME, localUserId));
}

}

void UserMappingRepository::saveKonturUserId(
    const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const Id& localUserId, const Id& konturUserId)
{
    auto executor = Connection::getExecutor(tx);

    auto key = createEntityKey(COLLECTION_NAME, localUserId);

    vector<CommandPtr> commands;
    auto oldRec = loadEntity<Id>(ctx, executor, COLLECTION_NAME, &cmdGetKonturUserId, &rowToKonturUserId, localUserId);
    if (oldRec)
        addRemoveCommands(tx, *oldRec, commands);
    commands.push_back(
        cmd("HSET %s %s %s", key.c_str(), FIELD_KONTUR_USER_ID, konturUserId.toStdString().c_str()));

    executor->execCommandsAndCheckForError(ctx, commands);
}

std::optional<Id> UserMappingRepository::findKonturUserId(
    const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const Id& localUserId)
{
    auto executor = Connection::getExecutor(tx);
    return loadEntity<Id>(ctx, executor, COLLECTION_NAME, &cmdGetKonturUserId, &rowToKonturUserId, localUserId);
}

}
}
}

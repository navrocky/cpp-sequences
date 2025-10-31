#include "key_container_files_repository.h"

#include <lib/core/exception.h>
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
static const char* COLLECTION_NAME = "key_container_files";

static const char* FIELD_ID = "id";
static const char* FIELD_NAME = "name";
static const char* FIELD_KEY_CONTAINER_ID = "key_container_id";
static const char* FIELD_BODY = "body";

optional<KeyContainerFile> rowToFile(const QVariant& v)
{
    auto r = v >> as<QList<QVariant>>();
    auto idVar = r[0];
    if (!idVar.isValid())
        return nullopt;
    auto body = QByteArray::fromBase64(r[3] >> as<QByteArray>());
    return KeyContainerFile {
        .id = r[0] >> as<Id>(),
        .name = r[1] >> as<QString>(),
        .keyContainerId = r[2] >> as<Id>(),
        .body = body,
    };
}

CommandPtr cmdGetFile(const Id& id)
{
    return cmdGetEntity(COLLECTION_NAME, id, { FIELD_ID, FIELD_NAME, FIELD_KEY_CONTAINER_ID, FIELD_BODY });
}

void addRemoveCommands(const DB::RWTransactionPtr& tx, const KeyContainerFile& file, vector<CommandPtr>& commands)
{
    commands.push_back(cmdDeleteEntity(COLLECTION_NAME, file.id));
    commands.push_back(cmdRemoveFromIndex(COLLECTION_NAME, file.id, FIELD_KEY_CONTAINER_ID, file.keyContainerId));
}

}

void KeyContainerFilesRepository::save(
    const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const KeyContainerFile& file)
{
    auto executor = Connection::getExecutor(tx);
    auto id = file.id.toStdString();
    auto name = file.name.toStdString();
    auto keyContainerId = file.keyContainerId.toStdString();
    auto body = file.body.toBase64().toStdString();

    auto key = createEntityKey(COLLECTION_NAME, file.id);

    vector<CommandPtr> commands;
    auto oldFile = loadEntity<KeyContainerFile>(ctx, executor, COLLECTION_NAME, &cmdGetFile, &rowToFile, file.id);
    if (oldFile)
        addRemoveCommands(tx, *oldFile, commands);
    commands.push_back(cmd("HSET %s %s %s %s %s %s %s %s %s", key.c_str(), FIELD_ID, id.c_str(), FIELD_NAME,
        name.c_str(), FIELD_KEY_CONTAINER_ID, keyContainerId.c_str(), FIELD_BODY, body.c_str()));
    commands.push_back(cmdAddToIndex(COLLECTION_NAME, file.id, FIELD_KEY_CONTAINER_ID, file.keyContainerId));

    executor->execCommandsAndCheckForError(ctx, commands);
}

std::vector<KeyContainerFile> KeyContainerFilesRepository::findByContainerId(
    const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const Id& keyContainerId)
{
    auto executor = Connection::getExecutor(tx);
    optional<IdSet> ids;
    intersectIdsByIndexValue(ctx, executor, ids, COLLECTION_NAME, FIELD_KEY_CONTAINER_ID, keyContainerId);
    return loadEntities<KeyContainerFile>(ctx, executor, COLLECTION_NAME, &cmdGetFile, &rowToFile, ids);
}

void KeyContainerFilesRepository::deleteByContainerId(
    const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const Id& containerId)
{
    auto executor = Connection::getExecutor(tx);
    optional<IdSet> ids;
    intersectIdsByIndexValue(ctx, executor, ids, COLLECTION_NAME, FIELD_KEY_CONTAINER_ID, containerId);

    auto files = loadEntities<KeyContainerFile>(ctx, executor, COLLECTION_NAME, &cmdGetFile, &rowToFile, ids);

    vector<CommandPtr> commands;
    for (const auto& file : files) {
        addRemoveCommands(tx, file, commands);
    }

    executor->execCommandsAndCheckForError(ctx, commands);
}
}
}

#include "key_container_files_repository.h"

#include <lib/db/sql/builder.h>
#include <lib/db/sql/connection.h>
#include <lib/db/sql/tools.h>

using namespace DB::Sql;

namespace KeyContainers {
namespace Sql {

namespace {

static const char* TABLE_NAME = "key_container_files";

static const char* FIELD_ID = "id";
static const char* FIELD_NAME = "name";
static const char* FIELD_KEY_CONTAINER_ID = "key_container_id";
static const char* FIELD_BODY = "body";

KeyContainers::KeyContainerFile rowToKeyContainerFile(const QSqlQuery& q)
{
    return {
        .id = getValueByName(q, FIELD_ID).toString(),
        .name = getValueByName(q, FIELD_NAME).toString(),
        .keyContainerId = getValueByName(q, FIELD_KEY_CONTAINER_ID).toString(),
        .body = getValueByName(q, FIELD_BODY).toByteArray(),
    };
}

}

void KeyContainerFilesRepository::save(
    const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const KeyContainerFile& file)
{
    executeQuery(ctx, Connection::getSqlDatabase(tx),
        insertInto(TABLE_NAME)
            ->set(FIELD_ID, file.id)
            ->set(FIELD_NAME, file.name)
            ->set(FIELD_KEY_CONTAINER_ID, file.keyContainerId)
            ->set(FIELD_BODY, file.body)
            ->onConflictUpdateAll(FIELD_ID));
}

std::vector<KeyContainerFile> KeyContainerFilesRepository::findByContainerId(
    const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const Id& keyContainerId)
{
    std::vector<KeyContainerFile> result;
    auto b
        = select()->allFields()->fromTable(TABLE_NAME)->where(eq(ident(FIELD_KEY_CONTAINER_ID), value(keyContainerId)));
    auto q = executeQuery(ctx, Connection::getSqlDatabase(tx), b);
    while (q.next()) {
        result.push_back(rowToKeyContainerFile(q));
    }
    return result;
}

void KeyContainerFilesRepository::deleteByContainerId(
    const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const Id& containerId)
{
    executeQuery(ctx, Connection::getSqlDatabase(tx),
        deleteFrom(TABLE_NAME)->where(eq(ident(FIELD_KEY_CONTAINER_ID), value(containerId))));
}
}
}

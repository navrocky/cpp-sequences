#include "sql_key_container_files_repository.h"

#include <lib/db/sql/builder.h>
#include <lib/db/sql/connection.h>
#include <lib/db/sql/tools.h>

using namespace DB::Sql;

namespace KeyContainers {

namespace {

KeyContainerFile rowToKeyContainerFile(const QSqlQuery& q)
{
    return {
        .id = getValueByName(q, "id").toString(),
        .name = getValueByName(q, "name").toString(),
        .keyContainerId = getValueByName(q, "key_container_id").toString(),
        .body = getValueByName(q, "body").toByteArray(),
    };
}

}

void SqlKeyContainerFilesRepository::save(const DB::RWTransactionPtr& tx, const KeyContainerFile& file)
{
    executeQuery(Connection::getSqlDatabase(tx),
        insertInto("key_container_files")
            ->add("id", file.id)
            ->add("name", file.name)
            ->add("key_container_id", file.keyContainerId)
            ->add("body", file.body)
            ->onConflictUpdateAll("id"));
}

std::vector<KeyContainerFile> SqlKeyContainerFilesRepository::findByContainerId(
    const DB::ROTransactionPtr& tx, const Id& keyContainerId)
{
    std::vector<KeyContainerFile> result;
    auto b = select()
                 ->allFields()
                 ->fromTable("key_container_files")
                 ->where(eq(ident("key_container_id"), value(keyContainerId)));
    auto q = executeQuery(Connection::getSqlDatabase(tx), b);
    while (q.next()) {
        result.push_back(rowToKeyContainerFile(q));
    }
    return result;
}

}

#pragma once

#include <QSqlQuery>

#include "../migration.h"
#include "../tools.h"

namespace DB {
namespace Sql {

class Migration202405031200_initial : public Migration {
public:
    MIGRATION_DESCR("202405031200", "initial")

    MIGRATION_IMPL(void apply(const QSqlDatabase& db) override {
        checkQueryResult(QSqlQuery("CREATE TABLE users_info("
                                   "id VARCHAR(32) PRIMARY KEY, "
                                   "external_id VARCHAR NOT NULL, "
                                   "name VARCHAR, "
                                   "email VARCHAR, "
                                   "created_at TIMESTAMP with time zone  NOT NULL, "
                                   "groups VARCHAR, "
                                   "roles VARCHAR)",
            db));

        checkQueryResult(QSqlQuery("CREATE TABLE key_containers("
                                   "id VARCHAR(32) PRIMARY KEY, "
                                   "name VARCHAR NOT NULL, "
                                   "alias VARCHAR, "
                                   "pin VARCHAR, "
                                   "user_info_id VARCHAR(32) REFERENCES users_info(id), "
                                   "created_at TIMESTAMP with time zone NOT NULL, "
                                   "group_name VARCHAR, "
                                   "metadata TEXT)",
            db));

        checkQueryResult(
            QSqlQuery("CREATE UNIQUE INDEX key_containers_name_group_idx ON key_containers(name, group_name)", db));
        checkQueryResult(
            QSqlQuery("CREATE UNIQUE INDEX key_containers_alias_group_idx ON key_containers(alias, group_name)", db));

        checkQueryResult(QSqlQuery("CREATE TABLE key_container_files("
                                   "id VARCHAR(32) PRIMARY KEY, "
                                   "name VARCHAR NOT NULL, "
                                   "key_container_id VARCHAR(32) REFERENCES key_containers(id) ON DELETE CASCADE, "
                                   "body BYTEA)",
            db));
    })
};

}
}

#pragma once

#include <QSqlQuery>

#include "../migration.h"
#include "../tools.h"

namespace DB {
namespace Sql {

class Migration202508071200_add_kontur_user_id_mapping : public Migration {
public:
    MIGRATION_DESCR("202508071200", "add_kontur_user_id_mapping")

    MIGRATION_IMPL(void apply(const QSqlDatabase& db) override {
        checkQueryResult(QSqlQuery("CREATE TABLE two_fa_kontur_user_mapping("
                                   "local_user_id VARCHAR(32) PRIMARY KEY, "
                                   "kontur_user_id VARCHAR NOT NULL)",
            db));
        checkQueryResult(
            QSqlQuery("ALTER TABLE key_containers ADD COLUMN two_factor_mode VARCHAR NOT NULL DEFAULT 'DEFAULT'", db));
        checkQueryResult(QSqlQuery(
            "CREATE UNIQUE INDEX two_fa_kontur_user_mapping_idx ON two_fa_kontur_user_mapping(kontur_user_id)", db));
    })
};

}
}

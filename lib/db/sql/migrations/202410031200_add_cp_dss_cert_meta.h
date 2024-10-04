#pragma once

#include <QSqlQuery>

#include "../migration.h"
#include "../tools.h"

namespace DB {
namespace Sql {

class Migration202410031200_add_cp_dss_cert_meta : public Migration {
public:
    MIGRATION_DESCR("202410031200", "add_cp_dss_cert_meta")

    MIGRATION_IMPL(void apply(const QSqlDatabase& db) override {
        checkQueryResult(QSqlQuery("CREATE TABLE cp_dss_cert_meta("
                                   "container_id VARCHAR(32) PRIMARY KEY, "
                                   "dss_id INT NOT NULL)",
                                   db));

        checkQueryResult(
            QSqlQuery("CREATE UNIQUE INDEX cp_dss_cert_meta_dss_id_idx ON cp_dss_cert_meta(dss_id)", db));
    })
};

}
}

#pragma once

#include <QSqlQuery>

#include "../migration.h"
#include "../tools.h"

namespace DB {
namespace Sql {

class Migration202410111200_add_container_type : public Migration {
public:
    MIGRATION_DESCR("202410111200", "add_container_type")

    MIGRATION_IMPL(void apply(const QSqlDatabase& db) override {
        checkQueryResult(QSqlQuery("ALTER TABLE key_containers ADD key_type VARCHAR(32)", db));
        checkQueryResult(QSqlQuery("ALTER TABLE key_containers ADD updated_at TIMESTAMP with time zone", db));
    })
};

}
}

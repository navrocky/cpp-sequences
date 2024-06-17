#pragma once

#include <lib/core/optional.hpp>

#include "migration.h"

namespace DB {
namespace Sql {

class MigrationExecutor {
public:
    MigrationExecutor(const QSqlDatabase& db, const QString& migrationsTableName = "migrations");
    void applyMigrations(const Migrations& migrations);
    void clearDb();

private:
    void ensureMigrationTableExists();
    nonstd::optional<DataMigration::Descriptor> findMigrationByKey(const QString& key);
    void saveMigration(const DataMigration::Descriptor& d);
    bool hasNewerMigrations(const QString& key);

    QSqlDatabase db;
    QString migrationsTableName;
};

}
}

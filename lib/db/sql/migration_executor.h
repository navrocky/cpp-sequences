#pragma once

#include <optional>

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
    std::optional<DataMigration::Descriptor> findMigrationByKey(const QString& key);
    void saveMigration(const DataMigration::Descriptor& d);
    bool hasNewerMigrations(const QString& key);

    QSqlDatabase db;
    QString migrationsTableName;
};

}
}

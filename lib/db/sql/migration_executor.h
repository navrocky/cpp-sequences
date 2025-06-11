#pragma once

#include <optional>

#include "migration.h"
#include "../migration_executor.h"

namespace DB {
namespace Sql {

class MigrationExecutor : public DB::MigrationExecutor<Migration> {
public:
    MigrationExecutor(const DB::ConnectionPtr& connection, const QString& migrationsTableName = "migrations");
    void clearDb(const ContextPtr& ctx) override;

private:
    void ensureMigrationTableExists() override;
    std::optional<DataMigration::Descriptor> findMigrationByKey(const ROTransactionPtr& tx,
                                                                const QString& key) override;
    void saveMigration(const RWTransactionPtr& tx, const DataMigration::Descriptor& d) override;
    bool hasNewerMigrations(const ROTransactionPtr& tx, const QString& key) override;
    void applyMigration(const RWTransactionPtr& tx, Migration* migration) override;
};
}
}

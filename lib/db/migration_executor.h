#pragma once

#include <QLoggingCategory>

#include <lib/core/definitions.h>

#include "connection.h"
#include "data_migration.h"

namespace DB {

template <typename M>
class MigrationExecutor {
public:
    using Migrations = std::vector<std::unique_ptr<M>>;
    using Logger = const QLoggingCategory& (*)();

    MigrationExecutor(
        Logger logger, const DB::ConnectionPtr& connection, const QString& migrationsTableName = "migrations")
        : connection(connection)
        , migrationsTableName(migrationsTableName)
        , logger(logger)
    {
    }
    virtual ~MigrationExecutor() { }

    void applyMigrations(const Migrations& migrations)
    {
        std::vector<M*> sortedMigrations(migrations.size());
        std::transform(
            migrations.begin(), migrations.end(), sortedMigrations.begin(), [](const auto& m) { return m.get(); });
        std::sort(sortedMigrations.begin(), sortedMigrations.end(),
            [](auto l, auto r) { return l->descriptor().key < r->descriptor().key; });
        ensureMigrationTableExists();

        std::vector<M*> migrationsToApply;

        runWithROTransaction(connection, [&](const ROTransactionPtr& tx) {
            for (const auto& m : sortedMigrations) {
                const auto& d = m->descriptor();
                auto existing = findMigrationByKey(tx, d.key);
                if (existing.has_value()) {
                    if (d.crc32 != existing->crc32) {
                        throw Core::InternalErrorException(
                            QString("<cd6e4c2a> Body of applied migration is changed: %1 %2").arg(d.key, d.name));
                    }
                } else {
                    if (hasNewerMigrations(tx, d.key)) {
                        throw Core::InternalErrorException(
                            QString("<62e7679c> Newer applied migrations are present").arg(d.key, d.name));
                    }
                    migrationsToApply.push_back(m);
                }
            }
        });

        for (auto m : migrationsToApply) {
            runWithRWTransaction(connection, [&](const RWTransactionPtr& tx) {
                qCDebug(logger) << "<1519d4ac> Apply migration" << m->descriptor().name;
                applyMigration(tx, m);
                saveMigration(tx, m->descriptor());
            });
        }
    }

    virtual void clearDb(const ContextPtr& ctx) = 0;

protected:
    DB::ConnectionPtr connection;
    QString migrationsTableName;

private:
    virtual void ensureMigrationTableExists() { };
    virtual std::optional<DataMigration::Descriptor> findMigrationByKey(const ROTransactionPtr& tx, const QString& key)
        = 0;
    virtual void saveMigration(const RWTransactionPtr& tx, const DataMigration::Descriptor& d) = 0;
    virtual bool hasNewerMigrations(const ROTransactionPtr& tx, const QString& key) = 0;
    virtual void applyMigration(const RWTransactionPtr& tx, M* migration) = 0;

    Logger logger;
};

}

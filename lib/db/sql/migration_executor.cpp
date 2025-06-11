#include "migration_executor.h"

#include <algorithm>

#include <QLoggingCategory>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>

#include <lib/core/exception.h>

#include "connection.h"
#include "tools.h"

namespace DB {
namespace Sql {

namespace {
Q_LOGGING_CATEGORY(log, "DB::Sql::MigrationExecutor")
}

MigrationExecutor::MigrationExecutor(const ConnectionPtr& connection, const QString& migrationsTableName)
    : DB::MigrationExecutor<Migration>(log, connection, migrationsTableName)
{
}

void MigrationExecutor::clearDb(const ContextPtr& ctx)
{
    runWithRWTransaction(connection, [](const auto& tx) {
        auto db = Connection::getSqlDatabase(tx);
        auto tables = db.tables();
        qCDebug(log) << "<984049a3> Clear database";
        for (const auto& tableName : qAsConst(tables)) {
            checkQueryResult(QSqlQuery(QString("DROP TABLE IF EXISTS \"%1\" CASCADE").arg(tableName), db));
        }
    });
}

void MigrationExecutor::ensureMigrationTableExists()
{
    runWithRWTransaction(connection, [&](const auto& tx) {
        auto db = Connection::getSqlDatabase(tx);
        if (db.tables().contains(migrationsTableName))
            return;
        qCDebug(log) << "<0cad7fd6> Create migrations table";
        checkQueryResult(QSqlQuery(QString("CREATE TABLE IF NOT EXISTS \"%1\" ("
                                           "key VARCHAR PRIMARY KEY, "
                                           "name VARCHAR NOT NULL, "
                                           "crc32 INT NOT NULL"
                                           ")")
                                       .arg(migrationsTableName),
            db));
    });
}

std::optional<DataMigration::Descriptor> MigrationExecutor::findMigrationByKey(
    const ROTransactionPtr& tx, const QString& key)
{
    auto db = Connection::getSqlDatabase(tx);
    QSqlQuery q(db);
    q.prepare(QString("SELECT key, name, crc32 FROM \"%1\" WHERE key = ? LIMIT 1").arg(migrationsTableName));
    q.addBindValue(key);
    q.exec();
    checkQueryResult(q);
    if (!q.next())
        return std::nullopt;
    return DataMigration::Descriptor {
        .key = q.value(0).toString(), .name = q.value(1).toString(), .crc32 = q.value(2).toUInt()
    };
}

void MigrationExecutor::saveMigration(const RWTransactionPtr& tx, const DataMigration::Descriptor& d)
{
    auto db = Connection::getSqlDatabase(tx);
    QSqlQuery q(db);
    q.prepare(QString("INSERT INTO \"%1\" (key, name, crc32) VALUES (?, ?, ?)").arg(migrationsTableName));
    q.addBindValue(d.key);
    q.addBindValue(d.name);
    q.addBindValue(static_cast<std::int32_t>(d.crc32));
    q.exec();
    checkQueryResult(q);
}

bool MigrationExecutor::hasNewerMigrations(const ROTransactionPtr& tx, const QString& key)
{
    auto db = Connection::getSqlDatabase(tx);
    QSqlQuery q(db);
    q.prepare(QString("SELECT key FROM \"%1\" WHERE key > ? LIMIT 1").arg(migrationsTableName));
    q.addBindValue(key);
    q.exec();
    checkQueryResult(q);
    return q.next();
}

void MigrationExecutor::applyMigration(const RWTransactionPtr& tx, Migration* migration)
{
    migration->apply(Connection::getSqlDatabase(tx));
}
}
}

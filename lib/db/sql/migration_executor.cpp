#include "migration_executor.h"

#include <algorithm>

#include <QLoggingCategory>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>

#include <lib/core/exception.h>

#include "tools.h"

namespace DB {
namespace Sql {

namespace {
Q_LOGGING_CATEGORY(log, "MigrationExecutor")
}

MigrationExecutor::MigrationExecutor(const QSqlDatabase& db, const QString& migrationsTableName)
    : db(db)
    , migrationsTableName(migrationsTableName)
{
}

void MigrationExecutor::applyMigrations(const Migrations& migrations)
{
    std::vector<Migration*> sortedMigrations(migrations.size());
    std::transform(
        migrations.begin(), migrations.end(), sortedMigrations.begin(), [](const auto& m) { return m.get(); });
    std::sort(sortedMigrations.begin(), sortedMigrations.end(),
        [](auto l, auto r) { return l->descriptor().key < r->descriptor().key; });
    ensureMigrationTableExists();
    for (const auto& m : sortedMigrations) {
        const auto& d = m->descriptor();
        auto existing = findMigrationByKey(d.key);
        if (existing.has_value()) {
            if (d.crc32 != existing->crc32) {
                throw Core::InternalErrorException(
                    QString("<cd6e4c2a> Body of applied migration is changed: %1 %2").arg(d.key, d.name));
            }
        } else {
            if (hasNewerMigrations(d.key)) {
                throw Core::InternalErrorException(
                    QString("<62e7679c> Newer applied migrations are present").arg(d.key, d.name));
            }
            qCDebug(log) << "<1519d4ac> Apply migration" << m->descriptor().name;
            runWithTransaction(db, [&]() {
                m->apply(db);
                saveMigration(d);
            });
        }
    }
}

void MigrationExecutor::clearDb()
{
    auto tables = db.tables();
    qCDebug(log) << "<984049a3> Clear database";
    for (const auto& tableName : qAsConst(tables)) {
        checkQueryResult(QSqlQuery(QString("DROP TABLE IF EXISTS \"%1\" CASCADE").arg(tableName), db));
    }
}

void MigrationExecutor::ensureMigrationTableExists()
{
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
}

nonstd::optional<DataMigration::Descriptor> MigrationExecutor::findMigrationByKey(const QString& key)
{
    QSqlQuery q(db);
    q.prepare(QString("SELECT key, name, crc32 FROM \"%1\" WHERE key = ? LIMIT 1").arg(migrationsTableName));
    q.addBindValue(key);
    q.exec();
    checkQueryResult(q);
    if (!q.next())
        return nonstd::nullopt;
    return DataMigration::Descriptor {
        .key = q.value(0).toString(), .name = q.value(1).toString(), .crc32 = q.value(2).toUInt()
    };
}

void MigrationExecutor::saveMigration(const DataMigration::Descriptor& d)
{
    QSqlQuery q(db);
    q.prepare(QString("INSERT INTO \"%1\" (key, name, crc32) VALUES (?, ?, ?)").arg(migrationsTableName));
    q.addBindValue(d.key);
    q.addBindValue(d.name);
    q.addBindValue(static_cast<std::int32_t>(d.crc32));
    q.exec();
    checkQueryResult(q);
}

bool MigrationExecutor::hasNewerMigrations(const QString& key)
{
    QSqlQuery q(db);
    q.prepare(QString("SELECT key FROM \"%1\" WHERE key > ? LIMIT 1").arg(migrationsTableName));
    q.addBindValue(key);
    q.exec();
    checkQueryResult(q);
    return q.next();
}

}
}

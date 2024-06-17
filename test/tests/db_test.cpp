// clazy:excludeall=non-pod-global-static

#include <QSqlError>

#include <lib/3rdparty/catch/catch.hpp>

#include <lib/core/exception.h>
#include <lib/db/sql/migration_executor.h>
#include <lib/db/sql/migrations.h>

using namespace DB;

QSqlDatabase openDb()
{
    QSqlDatabase db = QSqlDatabase::addDatabase("QPSQL");
    db.setHostName("localhost");
    db.setPort(25432);
    db.setDatabaseName("signer");
    db.setUserName("signer");
    db.setPassword("signer");
    bool ok = db.open();
    if (!ok) {
        throw Core::InternalErrorException(QString("<68a357cc> Cannot open database: %1").arg(db.lastError().text()));
    }
    return db;
}

TEST_CASE("Migrate SQL database", "[db]")
{
    auto db = openDb();

    Sql::MigrationExecutor executor(db, "migrations");
    executor.clearDb();
    executor.applyMigrations(Sql::getMigrations());
}

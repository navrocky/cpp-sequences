#include "tools.h"

#include <QFile>

#include <lib/core/exception.h>
#include <lib/core/finalize.h>
#include <lib/core/options.h>

#ifdef USE_SQL_STORAGE
#include <lib/db/sql/connection.h>
#include <lib/db/sql/migration_executor.h>
#include <lib/db/sql/migrations.h>
#endif

#ifdef USE_REDIS_STORAGE
#include <lib/db/redis/connection.h>
#include <lib/db/redis/migration_executor.h>
#include <lib/db/redis/migrations.h>
#endif

#define xstr(s) str(s)
#define str(s) #s

QString getResourceFilePath(const QString& name) { return QString::fromLocal8Bit(xstr(RESOURCES_DIR)) + "/" + name; }

QByteArray readResource(const QString& name)
{
    QFile f(getResourceFilePath(name));
    if (!f.open(QFile::ReadOnly))
        throw Core::InternalErrorException(QString("<bb18aa4> Cannot read resource: %1").arg(name));
    auto data = f.readAll();
    if (f.error() != QFileDevice::NoError) {
        throw Core::InternalErrorException(QString("<3073e635> File reading error: %1").arg(f.errorString()));
    }
    return data;
}

void writeFile(const QString& name, const QByteArray& data)
{
    QFile f(name);
    if (!f.open(QFile::WriteOnly))
        throw Core::InternalErrorException(QString("<8a25d327> Cannot open file for write: %1").arg(name));
    if (f.write(data) != data.size())
        throw Core::InternalErrorException("<0e693ce0> Cannot write data");
}

#ifdef USE_SQL_STORAGE

DB::ConnectionPtr createTestSqlConnection()
{
    auto opts = Core::Options("SIGNER_");
    auto dbOpts = opts.getGroup("db");

    DB::ConnectionPtr connection = std::make_shared<DB::Sql::Connection>(DB::Sql::Connection::Opts {
        .driver = "QPSQL",
        .hostName = dbOpts.getOrDefault<QString>("host", "localhost"),
        .port = dbOpts.getOrDefault<int>("port", 25432),
        .databaseName = dbOpts.getOrDefault<QString>("database", "signer"),
        .userName = dbOpts.getOrDefault<QString>("user", "signer"),
        .password = dbOpts.getOrDefault<QString>("password", "signer"),
    });

    DB::Sql::MigrationExecutor executor(connection);
    executor.clearDb();
    executor.applyMigrations(DB::Sql::getMigrations());

    return connection;
}
#endif

#ifdef USE_REDIS_STORAGE

DB::ConnectionPtr createTestRedisConnection()
{
    auto opts = Core::Options("SIGNER_");
    auto dbOpts = opts.getGroup("redis");
    DB::ConnectionPtr connection = std::make_shared<DB::Redis::Connection>(DB::Redis::Connection::Opts {
        .hostName = dbOpts.getOrDefault<QString>("host", "localhost"),
        .port = dbOpts.getOrDefault<int>("port", 26379),
    });

    DB::Redis::MigrationExecutor executor(connection);
    executor.clearDb();
    executor.applyMigrations(DB::Redis::getMigrations());

    return connection;
}
#endif

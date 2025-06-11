#include "tools.h"

#include <QFile>

#include <lib/config/env_config_provider.h>
#include <lib/config/qvariant_config_provider.h>
#include <lib/core/context.h>
#include <lib/core/exception.h>
#include <lib/core/finalize.h>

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

extern char** environ;

Config::ConfigNode createEnvConfigNode(const QString& prefix)
{
    return Config::ConfigNode(makeNNShared<Config::Context>(
        Config::Context { .configProviders = { makeNNShared<Config::EnvConfigProvider>(Config::EnvConfigProvider::Opts {
                              .prefix = prefix,
                              .envp = environ,
                          }) } }));
}

Config::ConfigNode createConfigNode(const QVariant& v, const Config::Path& path)
{
    return Config::ConfigNode(makeNNShared<Config::Context>(Config::Context {
                                  .configProviders = { makeNNShared<Config::QVariantConfigProvider>(v) },
                              }),
        Config::Path(path));
}

#ifdef USE_SQL_STORAGE

DB::ConnectionPtr createTestSqlConnection()
{
    Config::ConfigNode opts = createEnvConfigNode();
    auto dbOpts = opts["db"];
    DB::ConnectionPtr connection = std::make_shared<DB::Sql::Connection>(DB::Sql::Connection::Opts {
        .driver = "QPSQL",
        .hostName = dbOpts["host"].getOrDefault<QString>("localhost"),
        .port = dbOpts["port"].getOrDefault<int>(25432),
        .databaseName = dbOpts["database"].getOrDefault<QString>("signer"),
        .userName = dbOpts["user"].getOrDefault<QString>("signer"),
        .password = dbOpts["password"].getOrDefault<QString>("signer"),
    });

    auto ctx = std::make_shared<Context>();

    DB::Sql::MigrationExecutor executor(connection);
    executor.clearDb(ctx);
    executor.applyMigrations(DB::Sql::getMigrations());

    return connection;
}
#endif

#ifdef USE_REDIS_STORAGE

DB::ConnectionPtr createTestRedisConnection()
{
    auto opts = createEnvConfigNode();
    auto dbOpts = opts["redis"];
    DB::ConnectionPtr connection = std::make_shared<DB::Redis::Connection>(DB::Redis::Connection::Opts {
        .hostName = dbOpts["host"].getOrDefault<QString>("localhost"),
        .port = dbOpts["port"].getOrDefault<int>(26379),
    });

    auto ctx = std::make_shared<Context>();

    DB::Redis::MigrationExecutor executor(connection);
    executor.clearDb(ctx);
    executor.applyMigrations(DB::Redis::getMigrations());

    return connection;
}
#endif

#include "storages.h"

#include <QLoggingCategory>

#include <lib/core/exception.h>
#ifdef USE_CRYPTOPRO_DSS
#include <lib/cp_dss/mem/cert_meta_repository.h>
#endif
#include <lib/db/mem/connection.h>
#include <lib/key_containers/mem/key_container_files_repository.h>
#include <lib/key_containers/mem/key_containers_repository.h>
#include <lib/key_containers/mem/users_info_repository.h>
#ifdef USE_SQL_STORAGE
#ifdef USE_CRYPTOPRO_DSS
#include <lib/cp_dss/sql/cert_meta_repository.h>
#endif
#include <lib/db/sql/connection.h>
#include <lib/db/sql/migration_executor.h>
#include <lib/db/sql/migrations.h>
#include <lib/key_containers/sql/key_container_files_repository.h>
#include <lib/key_containers/sql/key_containers_repository.h>
#include <lib/key_containers/sql/users_info_repository.h>
#endif
#ifdef USE_REDIS_STORAGE
#ifdef USE_CRYPTOPRO_DSS
#include <lib/cp_dss/redis/cert_meta_repository.h>
#endif
#include <lib/db/redis/connection.h>
#include <lib/db/redis/migration_executor.h>
#include <lib/db/redis/migrations.h>
#include <lib/key_containers/redis/key_container_files_repository.h>
#include <lib/key_containers/redis/key_containers_repository.h>
#include <lib/key_containers/redis/users_info_repository.h>
#endif

using namespace std;

namespace Configuration {

namespace {
Q_LOGGING_CATEGORY(log, "Configuration::Storages")
}

Storages::Storages(const Core::Options& opts)
{
    auto dbOpts = opts.getGroup("db");

    auto driver = dbOpts.getOrDefault<QString>("driver", "MEM").toUpper();

    auto enableMigrations = dbOpts.getOrDefault<bool>("migrationsEnabled", true);
    if (!enableMigrations) {
        qCDebug(log) << "<619093a5> Migrations disabled in configuration";
    }

    if (driver == "QPSQL" || driver == "QSQLITE") {
        initSql(dbOpts, driver, enableMigrations);
    } else if (driver == "REDIS") {
        initRedis(dbOpts, enableMigrations);
    } else if (driver == "MEM") {
        initMemory(dbOpts);
    } else {
        throw Core::IllegalArgumentException(QString("<42645128> Database driver not supported: %1").arg(driver));
    }
}

void Storages::initSql(const Core::Options& opts, const QString& driver, bool enableMigrations)
{
#ifdef USE_SQL_STORAGE
    dbConnection = std::make_shared<DB::Sql::Connection>(DB::Sql::Connection::Opts {
        .driver = driver,
        .hostName = opts.getOrDefault<QString>("host", ""),
        .port = opts.getOrDefault<int>("port", 0),
        .databaseName = opts.getOrDefault<QString>("database", ""),
        .userName = opts.getOrDefault<QString>("user", ""),
        .password = opts.getOrDefault<QString>("password", ""),
    });

    keyContainersRepo = make_shared<KeyContainers::Sql::KeyContainersRepository>();
    keyContainerFilesRepo = make_shared<KeyContainers::Sql::KeyContainerFilesRepository>();
    usersInfoRepo = make_shared<KeyContainers::Sql::UsersInfoRepository>();
#ifdef USE_CRYPTOPRO_DSS
    dssCertMetaRepo = make_shared<CpDss::Sql::CertMetaRepository>();
#endif

    if (enableMigrations) {
        DB::Sql::MigrationExecutor executor(dbConnection);
        executor.applyMigrations(DB::Sql::getMigrations());
    }
#else
    throw Core::InternalErrorException("<c06933de> SQL storage support disabled during build");
#endif
}

void Storages::initMemory(const Core::Options& opts)
{
    dbConnection = std::make_shared<DB::Mem::Connection>();
    usersInfoRepo = std::make_shared<KeyContainers::Mem::UsersInfoRepository>();
    keyContainerFilesRepo = std::make_shared<KeyContainers::Mem::KeyContainerFilesRepository>();
    keyContainersRepo
        = std::make_shared<KeyContainers::Mem::KeyContainersRepository>(usersInfoRepo, keyContainerFilesRepo);
#ifdef USE_CRYPTOPRO_DSS
    dssCertMetaRepo = make_shared<CpDss::Mem::CertMetaRepository>();
#endif
}

void Storages::initRedis(const Core::Options& opts, bool enableMigrations)
{
#ifdef USE_REDIS_STORAGE
    auto conn = std::make_shared<DB::Redis::Connection>(DB::Redis::Connection::Opts {
        .hostName = opts.getOrDefault<QString>("host", "localhost"),
        .username = opts.getOrDefault<QString>("user", ""),
        .password = opts.getOrDefault<QString>("password", ""),
        .port = opts.getOrDefault<int>("port", 6379),
        .poolSize = opts.getOrDefault<size_t>("poolSize", 5),
        .connectionTimeoutMs = opts.getOrDefault<int>("connectionTimeoutMs", 10000),
    });
    dbConnection = conn;

    conn->checkConnection();

    keyContainerFilesRepo = std::make_shared<KeyContainers::Redis::KeyContainerFilesRepository>();
    usersInfoRepo = std::make_shared<KeyContainers::Redis::UsersInfoRepository>();
    keyContainersRepo
        = std::make_shared<KeyContainers::Redis::KeyContainersRepository>(usersInfoRepo, keyContainerFilesRepo);
#ifdef USE_CRYPTOPRO_DSS
    dssCertMetaRepo = make_shared<CpDss::Redis::CertMetaRepository>();
#endif

    if (enableMigrations) {
        DB::Redis::MigrationExecutor executor(dbConnection);
        executor.applyMigrations(DB::Redis::getMigrations());
    }
#else
    throw Core::InternalErrorException("<f35fe915> Redis storage support disabled during build");
#endif
}
}

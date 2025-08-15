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
#include <lib/two_factor/kontur/mem/user_mapping_repository.h>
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
#include <lib/two_factor/kontur/sql/user_mapping_repository.h>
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
#include <lib/two_factor/kontur/redis/user_mapping_repository.h>
#endif

using namespace std;

namespace Configuration {

namespace {
Q_LOGGING_CATEGORY(log, "Configuration::Storages")
}

Storages::Storages(const Config::ConfigNode& opts)
{
    const auto& dbOpts = opts["db"];

    auto driver = dbOpts["driver"].getOrDefault<QString>("MEM").toUpper();

    auto enableMigrations = dbOpts["migrationsEnabled"].getOrDefault<bool>(true);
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

void Storages::initSql(const Config::ConfigNode& opts, const QString& driver, bool enableMigrations)
{
#ifdef USE_SQL_STORAGE
    dbConnection = std::make_shared<DB::Sql::Connection>(DB::Sql::Connection::Opts {
        .driver = driver,
        .hostName = opts["host"].getOrDefault<QString>(),
        .port = opts["port"].getOrDefault<int>(0),
        .databaseName = opts["database"].getOrDefault<QString>(""),
        .userName = opts["user"].getOrDefault<QString>(""),
        .password = opts["password"].getOrDefault<QString>(""),
    });

    keyContainersRepo = make_shared<KeyContainers::Sql::KeyContainersRepository>();
    keyContainerFilesRepo = make_shared<KeyContainers::Sql::KeyContainerFilesRepository>();
    usersInfoRepo = make_shared<KeyContainers::Sql::UsersInfoRepository>();
    konturUserMappingRepository = make_shared<TwoFactor::Kontur::Sql::UserMappingRepository>();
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

void Storages::initMemory(const Config::ConfigNode& opts)
{
    dbConnection = std::make_shared<DB::Mem::Connection>();
    usersInfoRepo = std::make_shared<KeyContainers::Mem::UsersInfoRepository>();
    keyContainerFilesRepo = std::make_shared<KeyContainers::Mem::KeyContainerFilesRepository>();
    keyContainersRepo
        = std::make_shared<KeyContainers::Mem::KeyContainersRepository>(usersInfoRepo, keyContainerFilesRepo);
    konturUserMappingRepository = make_shared<TwoFactor::Kontur::Mem::UserMappingRepository>();
#ifdef USE_CRYPTOPRO_DSS
    dssCertMetaRepo = make_shared<CpDss::Mem::CertMetaRepository>();
#endif
}

void Storages::initRedis(const Config::ConfigNode& opts, bool enableMigrations)
{
#ifdef USE_REDIS_STORAGE
    auto conn = std::make_shared<DB::Redis::Connection>(DB::Redis::Connection::Opts {
        .hostName = opts["host"].getOrDefault<QString>("localhost"),
        .username = opts["user"].getOrDefault<QString>(""),
        .password = opts["password"].getOrDefault<QString>(""),
        .port = opts["port"].getOrDefault<int>(6379),
        .poolSize = opts["poolSize"].getOrDefault<size_t>(5),
        .connectionTimeoutMs = opts["connectionTimeoutMs"].getOrDefault<int>(10000),
    });
    dbConnection = conn;

    auto ctx = std::make_shared<Context>();

    conn->checkConnection(ctx);

    keyContainerFilesRepo = std::make_shared<KeyContainers::Redis::KeyContainerFilesRepository>();
    usersInfoRepo = std::make_shared<KeyContainers::Redis::UsersInfoRepository>();
    keyContainersRepo
        = std::make_shared<KeyContainers::Redis::KeyContainersRepository>(usersInfoRepo, keyContainerFilesRepo);
    konturUserMappingRepository = make_shared<TwoFactor::Kontur::Redis::UserMappingRepository>();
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

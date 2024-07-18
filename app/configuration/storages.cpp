#include "storages.h"

#include <lib/core/exception.h>
#include <lib/db/mem/connection.h>
#include <lib/key_containers/mem_key_container_files_repository.h>
#include <lib/key_containers/mem_key_containers_repository.h>
#include <lib/key_containers/mem_users_info_repository.h>
#include <lib/key_containers/sql_key_container_files_repository.h>
#include <lib/key_containers/sql_key_containers_repository.h>
#include <lib/key_containers/sql_users_info_repository.h>
#ifdef USE_SQL_STORAGE
#include <lib/db/sql/connection.h>
#include <lib/db/sql/migration_executor.h>
#include <lib/db/sql/migrations.h>
#endif

namespace Configuration {

Storages::Storages(const Core::Options& opts)
{
    auto dbOpts = opts.getGroup("db");

    auto driver = dbOpts.getOrDefault<QString>("driver", "MEM");

    if (driver == "QPSQL" || driver == "QSQLITE") {
        initSql(dbOpts, driver);
    } else if (driver == "MEM") {
        initMemory(dbOpts);
    } else {
        throw Core::IllegalArgumentException(QString("<42645128> Database driver not supported: %1").arg(driver));
    }
}

void Storages::initSql(const Core::Options& opts, const QString& driver)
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

    keyContainersRepo = std::make_shared<KeyContainers::SqlKeyContainersRepository>();
    keyContainerFilesRepo = std::make_shared<KeyContainers::SqlKeyContainerFilesRepository>();
    usersInfoRepo = std::make_shared<KeyContainers::SqlUsersInfoRepository>();

    DB::runWithROTransaction(dbConnection, [](auto tx) {
        DB::Sql::MigrationExecutor executor(DB::Sql::Connection::getSqlDatabase(tx));
        executor.applyMigrations(DB::Sql::getMigrations());
    });
#else
    throw Core::InternalErrorException("<c06933de> SQL storage support disabled during build");
#endif
}

void Storages::initMemory(const Core::Options& opts)
{
    dbConnection = std::make_shared<DB::Mem::Connection>();
    usersInfoRepo = std::make_shared<KeyContainers::MemUsersInfoRepository>();
    keyContainersRepo = std::make_shared<KeyContainers::MemKeyContainersRepository>(usersInfoRepo);
    keyContainerFilesRepo = std::make_shared<KeyContainers::MemKeyContainerFilesRepository>();
}
}

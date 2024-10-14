#pragma once

#include <lib/core/options.h>
#include <lib/cp_dss/definitions.h>
#include <lib/db/definitions.h>
#include <lib/key_containers/definitions.h>

namespace Configuration {

class Storages {
public:
    Storages(const Core::Options& opts);

    DB::ConnectionPtr dbConnection;
    KeyContainers::KeyContainersRepositoryPtr keyContainersRepo;
    KeyContainers::KeyContainerFilesRepositoryPtr keyContainerFilesRepo;
    KeyContainers::UsersInfoRepositoryPtr usersInfoRepo;
    CpDss::CertMetaRepositoryPtr dssCertMetaRepo;

    DB::ConnectionNNPtr getDbConnection() { return cpp::check_not_null(dbConnection); };
    CpDss::CertMetaRepositoryNNPtr getDssCertMetaRepo() { return cpp::check_not_null(dssCertMetaRepo); };
    KeyContainers::UsersInfoRepositoryNNPtr getUsersInfoRepo() { return cpp::check_not_null(usersInfoRepo); };
    KeyContainers::KeyContainersRepositoryNNPtr getKeyContainersRepo() { return cpp::check_not_null(keyContainersRepo); };
    KeyContainers::KeyContainerFilesRepositoryNNPtr getKeyContainerFilesRepo() { return cpp::check_not_null(keyContainerFilesRepo); };

private:
    void initSql(const Core::Options& opts, const QString& driver, bool enableMigrations);
    void initMemory(const Core::Options& opts);
    void initRedis(const Core::Options& opts, bool enableMigrations);
};

}

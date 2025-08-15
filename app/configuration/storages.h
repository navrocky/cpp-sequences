#pragma once

#include <lib/config/config_node.h>
#include <lib/cp_dss/definitions.h>
#include <lib/db/definitions.h>
#include <lib/key_containers/definitions.h>
#include <lib/two_factor/kontur/definitions.h>

namespace Configuration {

class Storages {
public:
    Storages(const Config::ConfigNode& opts);

    DB::ConnectionPtr dbConnection;
    KeyContainers::KeyContainersRepositoryPtr keyContainersRepo;
    KeyContainers::KeyContainerFilesRepositoryPtr keyContainerFilesRepo;
    KeyContainers::UsersInfoRepositoryPtr usersInfoRepo;
    TwoFactor::Kontur::UserMappingRepositoryPtr konturUserMappingRepository;

    DB::ConnectionNNPtr getDbConnection() { return cpp::check_not_null(dbConnection); };
    KeyContainers::UsersInfoRepositoryNNPtr getUsersInfoRepo() { return cpp::check_not_null(usersInfoRepo); };
    KeyContainers::KeyContainersRepositoryNNPtr getKeyContainersRepo()
    {
        return cpp::check_not_null(keyContainersRepo);
    };
    KeyContainers::KeyContainerFilesRepositoryNNPtr getKeyContainerFilesRepo()
    {
        return cpp::check_not_null(keyContainerFilesRepo);
    };
    TwoFactor::Kontur::UserMappingRepositoryNNPtr getKonturUserMappingRepository()
    {
        return cpp::check_not_null(konturUserMappingRepository);
    }

#ifdef USE_CRYPTOPRO_DSS
    CpDss::CertMetaRepositoryPtr dssCertMetaRepo;
    CpDss::CertMetaRepositoryNNPtr getDssCertMetaRepo() { return cpp::check_not_null(dssCertMetaRepo); };
#endif

private:
    void initSql(const Config::ConfigNode& opts, const QString& driver, bool enableMigrations);
    void initMemory(const Config::ConfigNode& opts);
    void initRedis(const Config::ConfigNode& opts, bool enableMigrations);
};

}

#pragma once

#include <common/options.h>
#include <lib/db/definitions.h>
#include <lib/key_containers/definitions.h>

namespace Configuration {

class Storages {
public:
    Storages(const Options& opts);

    DB::ConnectionPtr dbConnection;
    KeyContainers::KeyContainersRepositoryPtr keyContainersRepo;
    KeyContainers::KeyContainerFilesRepositoryPtr keyContainerFilesRepo;
    KeyContainers::UsersInfoRepositoryPtr usersInfoRepo;

private:
    void initSql(const Options& opts, const QString& driver);
    void initMemory(const Options& opts);
};

}

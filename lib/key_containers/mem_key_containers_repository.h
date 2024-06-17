#pragma once

#include <map>

#include <lib/key_containers/key_containers.h>
#include <lib/key_containers/users_info.h>

namespace KeyContainers {

class MemKeyContainersRepository : public KeyContainers::KeyContainersRepository {
public:
    MemKeyContainersRepository(const KeyContainers::UsersInfoRepositoryPtr& userInfoRepository);

    std::vector<KeyContainers::KeyContainer> findAll(const DB::ROTransactionPtr& tx,
        const KeyContainers::KeyContainersFilter& filter, const Paging& paging) override;
    void save(const DB::RWTransactionPtr& tx, const KeyContainers::KeyContainer& c) override;

    std::map<Id, KeyContainers::KeyContainer> containers;

private:
    KeyContainers::UsersInfoRepositoryPtr userInfoRepository;
};

}

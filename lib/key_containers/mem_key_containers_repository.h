#pragma once

#include <map>

#include <lib/key_containers/key_containers.h>
#include <lib/key_containers/users_info.h>

namespace KeyContainers {

class MemKeyContainersRepository : public KeyContainers::KeyContainersRepository {
public:
    MemKeyContainersRepository(const KeyContainers::UsersInfoRepositoryPtr& userInfoRepository);

    size_t count(const DB::ROTransactionPtr& tx, const KeyContainersFilter& filter) override;
    std::vector<KeyContainers::KeyContainer> findAll(const DB::ROTransactionPtr& tx,
        const KeyContainers::KeyContainersFilter& filter, const Paging& paging) override;
    void save(const DB::RWTransactionPtr& tx, const KeyContainers::KeyContainer& c) override;
    void remove(const DB::RWTransactionPtr& tx, const Id& id) override;

    std::map<Id, KeyContainers::KeyContainer> containers;

private:
    bool doFilter(const DB::ROTransactionPtr& tx, const KeyContainersFilter& filter, const KeyContainer& c);

    KeyContainers::UsersInfoRepositoryPtr userInfoRepository;
};
}

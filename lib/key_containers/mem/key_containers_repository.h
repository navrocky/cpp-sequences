#pragma once

#include <map>

#include "../key_containers.h"

namespace KeyContainers {
namespace Mem {

class KeyContainersRepository : public KeyContainers::KeyContainersRepository {
public:
    KeyContainersRepository(const KeyContainers::UsersInfoRepositoryPtr& userInfoRepository,
        const KeyContainers::KeyContainerFilesRepositoryPtr& filesRepository);

    size_t count(const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const KeyContainersFilter& filter) override;
    std::vector<KeyContainers::KeyContainer> findAll(const ContextPtr& ctx, const DB::ROTransactionPtr& tx,
        const KeyContainers::KeyContainersFilter& filter, const Paging& paging) override;
    void save(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const KeyContainers::KeyContainer& c) override;
    void remove(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const Id& id) override;

    std::map<Id, KeyContainers::KeyContainer> containers;

private:
    bool doFilter(const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const KeyContainersFilter& filter,
        const KeyContainer& c);

    KeyContainers::UsersInfoRepositoryPtr userInfoRepository;
    KeyContainers::KeyContainerFilesRepositoryPtr filesRepository;
};

}
}

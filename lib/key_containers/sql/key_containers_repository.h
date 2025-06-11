#pragma once

#include "../key_containers.h"

namespace KeyContainers {
namespace Sql {

class KeyContainersRepository : public KeyContainers::KeyContainersRepository {
public:
    size_t count(const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const KeyContainersFilter& filter) override;
    std::vector<KeyContainer> findAll(const ContextPtr& ctx, const DB::ROTransactionPtr& tx,
        const KeyContainersFilter& filter = {}, const Paging& paging = {}) override;
    void save(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const KeyContainer& c) override;
    void remove(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const Id& id) override;
};

}
}

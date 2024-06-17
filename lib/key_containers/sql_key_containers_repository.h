#pragma once

#include "key_containers.h"

namespace KeyContainers {

class SqlKeyContainersRepository : public KeyContainersRepository {
public:
    std::vector<KeyContainer> findAll(
        const DB::ROTransactionPtr& tx, const KeyContainersFilter& filter = {}, const Paging& paging = {}) override;
    void save(const DB::RWTransactionPtr& tx, const KeyContainer& c) override;
};

}

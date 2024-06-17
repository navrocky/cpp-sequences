#pragma once

#include "key_containers.h"

namespace KeyContainers {

class SqlKeyContainerFilesRepository : public KeyContainerFilesRepository {
public:
    void save(const DB::RWTransactionPtr& tx, const KeyContainerFile& file) override;
    std::vector<KeyContainerFile> findByContainerId(const DB::ROTransactionPtr& tx, const Id& keyContainerId) override;
};
}

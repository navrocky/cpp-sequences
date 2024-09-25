#pragma once

#include "../key_containers.h"

namespace KeyContainers {
namespace Sql {

class KeyContainerFilesRepository : public KeyContainers::KeyContainerFilesRepository {
public:
    void save(const DB::RWTransactionPtr& tx, const KeyContainerFile& file) override;
    std::vector<KeyContainerFile> findByContainerId(const DB::ROTransactionPtr& tx, const Id& keyContainerId) override;
    void deleteByContainerId(const DB::RWTransactionPtr& tx, const Id& containerId) override;
};
}
}

#pragma once

#include "../key_containers.h"

namespace KeyContainers {
namespace Redis {

class KeyContainerFilesRepository : public KeyContainers::KeyContainerFilesRepository {
public:
    void save(
        const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const KeyContainers::KeyContainerFile& file) override;
    std::vector<KeyContainers::KeyContainerFile> findByContainerId(
        const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const Id& keyContainerId) override;
    void deleteByContainerId(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const Id& containerId) override;
};
}
}

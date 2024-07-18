#pragma once

#include <map>

#include <lib/key_containers/key_containers.h>

namespace KeyContainers {

class MemKeyContainerFilesRepository : public KeyContainers::KeyContainerFilesRepository {
public:
    void save(const DB::RWTransactionPtr& tx, const KeyContainers::KeyContainerFile& file) override;
    std::vector<KeyContainers::KeyContainerFile> findByContainerId(
        const DB::ROTransactionPtr& tx, const Id& keyContainerId) override;

    std::map<Id, KeyContainers::KeyContainerFile> files;
};

}

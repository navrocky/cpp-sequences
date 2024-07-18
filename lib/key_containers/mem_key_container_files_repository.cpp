#include "mem_key_container_files_repository.h"

#include <lib/core/exception.h>

namespace KeyContainers {

void MemKeyContainerFilesRepository::save(const DB::RWTransactionPtr& tx, const KeyContainers::KeyContainerFile& file)
{
    files[file.id] = file;
}

std::vector<KeyContainers::KeyContainerFile> MemKeyContainerFilesRepository::findByContainerId(
    const DB::ROTransactionPtr& tx, const Id& keyContainerId)
{
    throw Core::TODOException("<84323680>");
}

}

#include "key_container_files_repository.h"

#include <lib/core/exception.h>
#include <lib/core/std_tools.h>

namespace KeyContainers {
namespace Mem {

void KeyContainerFilesRepository::save(
    const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const KeyContainers::KeyContainerFile& file)
{
    files[file.id] = file;
}

std::vector<KeyContainers::KeyContainerFile> KeyContainerFilesRepository::findByContainerId(
    const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const Id& keyContainerId)
{
    return files
        >> filterToVector<Files::value_type>([&](const auto& v) { return v.second.keyContainerId == keyContainerId; })
        >> mapToVector([](const auto& v) { return v.second; });
}

void KeyContainerFilesRepository::deleteByContainerId(
    const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const Id& containerId)
{
    auto idsToDelete = files
        >> filterToVector<Files::value_type>([&](const auto& v) { return v.second.keyContainerId == containerId; })
        >> mapToVector([](const auto& v) { return v.first; }) >> toSet();

    for (const auto& id : idsToDelete) {
        files.erase(id);
    }
}
}
}

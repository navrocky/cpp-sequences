#include "key_containers_repository.h"

#include <lib/core/exception.h>
#include <lib/core/std_tools.h>

#include "test/tools.h"

namespace KeyContainers {
namespace Mem {

KeyContainersRepository::KeyContainersRepository(const KeyContainers::UsersInfoRepositoryPtr& userInfoRepository,
    const KeyContainers::KeyContainerFilesRepositoryPtr& filesRepository)
    : userInfoRepository(userInfoRepository)
    , filesRepository(filesRepository)
{
}

bool KeyContainersRepository::doFilter(
    const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const KeyContainersFilter& filter, const KeyContainer& c)
{
    if (!filter.ids.empty() && !(filter.ids >> contains(c.id)))
        return false;
    if (!filter.alias.isEmpty() && c.alias != filter.alias)
        return false;
    if (!filter.idOrNameOrAlias.isEmpty()) {
        if (c.name != filter.idOrNameOrAlias && c.id != filter.idOrNameOrAlias && c.alias != filter.idOrNameOrAlias)
            return false;
    }
    if (!filter.name.isEmpty() && c.name != filter.name)
        return false;
    if (!filter.ownerExternalId.isEmpty()) {
        if (!c.userInfoId)
            return false;
        auto userInfo = userInfoRepository->findOne(ctx, tx, { .ids = { *c.userInfoId } });
        if (!userInfo)
            return false;
        if (userInfo->externalId != filter.ownerExternalId)
            return false;
    }
    if (!filter.groups.empty()) {
        if (!(filter.groups >> contains(c.group)))
            return false;
    }
    return true;
}

size_t KeyContainersRepository::count(
    const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const KeyContainersFilter& filter)
{
    size_t cnt = 0;
    for (const auto& c : containers) {
        if (doFilter(ctx, tx, filter, c.second))
            cnt++;
    }
    return cnt;
}

std::vector<KeyContainer> KeyContainersRepository::findAll(const ContextPtr& ctx, const DB::ROTransactionPtr& tx,
    const KeyContainers::KeyContainersFilter& filter, const Paging& paging)
{
    std::vector<KeyContainers::KeyContainer> result;
    for (const auto& c : containers) {
        if (doFilter(ctx, tx, filter, c.second))
            result.push_back(c.second);
    }
    return getPage(result, paging);
}

void KeyContainersRepository::save(
    const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const KeyContainers::KeyContainer& c)
{
    containers[c.id] = c;
}

void KeyContainersRepository::remove(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const Id& id)
{
    auto it = containers.find(id);
    if (it == containers.end())
        throw Core::NotFoundException("<8146d199> Container not found");
    containers.erase(it);
    filesRepository->deleteByContainerId(ctx, tx, id);
}

}
}

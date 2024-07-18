#include "mem_key_containers_repository.h"

#include <lib/core/exception.h>
#include <lib/core/std_tools.h>

#include "test/tools.h"

namespace KeyContainers {

MemKeyContainersRepository::MemKeyContainersRepository(const KeyContainers::UsersInfoRepositoryPtr& userInfoRepository)
    : userInfoRepository(userInfoRepository)
{
}

bool MemKeyContainersRepository::doFilter(
    const DB::ROTransactionPtr& tx, const KeyContainersFilter& filter, const KeyContainer& c)
{
    if (!filter.ids.empty()) {
        if (!(filter.ids >> contains(c.id)))
            return false;
    }
    if (!filter.alias.isEmpty())
        throw Core::TODOException("<869229cf>");
    if (!filter.idOrNameOrAlias.isEmpty()) {
        if (c.name != filter.idOrNameOrAlias && c.id != filter.idOrNameOrAlias && c.alias != filter.idOrNameOrAlias)
            return false;
    }
    if (!filter.name.isEmpty())
        throw Core::TODOException("<7397aa7e>");
    if (!filter.ownerExternalId.isEmpty()) {
        auto userInfo = userInfoRepository->findOne(tx, { .ids = { c.userInfoId } });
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

size_t MemKeyContainersRepository::count(const DB::ROTransactionPtr& tx, const KeyContainersFilter& filter)
{
    size_t cnt = 0;
    for (const auto& c : containers) {
        if (doFilter(tx, filter, c.second))
            cnt++;
    }
    return cnt;
}

std::vector<KeyContainer> MemKeyContainersRepository::findAll(
    const DB::ROTransactionPtr& tx, const KeyContainers::KeyContainersFilter& filter, const Paging& paging)
{
    std::vector<KeyContainers::KeyContainer> result;
    for (const auto& c : containers) {
        if (doFilter(tx, filter, c.second))
            result.push_back(c.second);
    }
    return getPage(result, paging);
}

void MemKeyContainersRepository::save(const DB::RWTransactionPtr& tx, const KeyContainers::KeyContainer& c)
{
    containers[c.id] = c;
}

void MemKeyContainersRepository::remove(const DB::RWTransactionPtr& tx, const Id& id)
{
    auto it = containers.find(id);
    if (it == containers.end())
        throw Core::NotFoundException("<8146d199> Container not found");
    containers.erase(it);
}
}

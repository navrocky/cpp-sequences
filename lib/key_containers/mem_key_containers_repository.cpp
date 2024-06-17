#include "mem_key_containers_repository.h"

#include <lib/core/exception.h>
#include <lib/core/std_tools.h>

#include "test/tools.h"

namespace KeyContainers {

MemKeyContainersRepository::MemKeyContainersRepository(const KeyContainers::UsersInfoRepositoryPtr& userInfoRepository)
    : userInfoRepository(userInfoRepository)
{
}

std::vector<KeyContainers::KeyContainer> MemKeyContainersRepository::findAll(
    const DB::ROTransactionPtr& tx, const KeyContainers::KeyContainersFilter& filter, const Paging& paging)
{
    std::vector<KeyContainers::KeyContainer> result;
    for (const auto& c : containers) {
        if (!filter.ids.empty()) {
            if (!(filter.ids >> contains(c.second.id)))
                continue;
        }
        if (!filter.alias.isEmpty())
            throw Core::TODOException("<869229cf>");
        if (!filter.idOrNameOrAlias.isEmpty()) {
            if (c.second.name != filter.idOrNameOrAlias && c.second.id != filter.idOrNameOrAlias
                && c.second.alias != filter.idOrNameOrAlias)
                continue;
        }
        if (!filter.name.isEmpty())
            throw Core::TODOException("<7397aa7e>");
        if (!filter.ownerExternalId.isEmpty()) {
            auto userInfo = userInfoRepository->findOne(tx, { .ids = { c.second.userInfoId } });
            if (!userInfo)
                continue;
            if (userInfo->externalId != filter.ownerExternalId)
                continue;
        }
        if (!filter.groups.empty()) {
            if (!(filter.groups >> contains(c.second.group)))
                continue;
        }
        result.push_back(c.second);
    }
    return getPage(result, paging);
}

void MemKeyContainersRepository::save(const DB::RWTransactionPtr& tx, const KeyContainers::KeyContainer& c)
{
    containers[c.id] = c;
}

}

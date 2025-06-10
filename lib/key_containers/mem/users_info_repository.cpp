#include "users_info_repository.h"

#include <lib/core/exception.h>
#include <lib/core/std_tools.h>

namespace KeyContainers {
namespace Mem {

std::optional<UserInfo> UsersInfoRepository::findById(
    const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const Id& id)
{
    auto it = infos.find(id);
    return it == infos.end() ? std::optional<UserInfo>() : it->second;
}

std::optional<KeyContainers::UserInfo> UsersInfoRepository::findOne(
    const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const KeyContainers::UsersInfoFilter& filter)
{
    for (const auto& p : infos) {
        if (!filter.ids.empty() && !(filter.ids >> contains(p.second.id)))
            continue;
        if (!filter.email.isEmpty() && p.second.email != filter.email)
            continue;
        if (!filter.externalId.isEmpty() && p.second.externalId != filter.externalId)
            continue;
        if (!filter.name.isEmpty() && p.second.name != filter.name)
            continue;
        return p.second;
    }

    return std::nullopt;
}

void UsersInfoRepository::save(
    const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const KeyContainers::UserInfo& info)
{
    infos[info.id] = info;
}

}
}

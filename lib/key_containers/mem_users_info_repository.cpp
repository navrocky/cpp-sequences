#include "mem_users_info_repository.h"

#include <lib/core/exception.h>
#include <lib/core/std_tools.h>

namespace KeyContainers {

nonstd::optional<KeyContainers::UserInfo> MemUsersInfoRepository::findOne(
    const DB::ROTransactionPtr& tx, const KeyContainers::UsersInfoFilter& filter)
{
    for (const auto& p : infos) {
        if (!filter.ids.empty()) {
            if (!(filter.ids >> contains(p.second.id)))
                continue;
        }
        if (!filter.email.isEmpty())
            throw Core::TODOException("<b3d701ed>");
        if (!filter.externalId.isEmpty()) {
            if (p.second.externalId != filter.externalId)
                continue;
        }
        if (!filter.name.isEmpty()) {
            if (p.second.name != filter.name)
                continue;
        }
        return p.second;
    }

    return nonstd::nullopt;
}

void MemUsersInfoRepository::save(const DB::RWTransactionPtr& tx, const KeyContainers::UserInfo& info)
{
    infos[info.id] = info;
}

}

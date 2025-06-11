#pragma once

#include <map>

#include "../users_info.h"

namespace KeyContainers {
namespace Mem {

class UsersInfoRepository : public KeyContainers::UsersInfoRepository {
public:
    std::optional<UserInfo> findById(const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const Id& id) override;
    std::optional<KeyContainers::UserInfo> findOne(
        const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const KeyContainers::UsersInfoFilter& filter) override;
    void save(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const KeyContainers::UserInfo& info) override;

    std::map<Id, KeyContainers::UserInfo> infos;
};
}
}

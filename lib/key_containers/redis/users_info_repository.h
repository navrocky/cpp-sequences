#pragma once

#include "../users_info.h"

namespace KeyContainers {
namespace Redis {

class UsersInfoRepository : public KeyContainers::UsersInfoRepository {
public:
    std::optional<UserInfo> findById(const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const Id& id) override;
    std::optional<UserInfo> findOne(
        const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const UsersInfoFilter& filter) override;
    void save(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const UserInfo& info) override;
};
}
}

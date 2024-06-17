#pragma once

#include <lib/key_containers/users_info.h>

namespace KeyContainers {

class SqlUsersInfoRepository : public UsersInfoRepository {
public:
    nonstd::optional<UserInfo> findOne(const DB::ROTransactionPtr& tx, const UsersInfoFilter& filter) override;
    void save(const DB::RWTransactionPtr& tx, const UserInfo& info) override;
};
}

#pragma once

#include <map>

#include <lib/key_containers/users_info.h>

namespace KeyContainers {

class MemUsersInfoRepository : public KeyContainers::UsersInfoRepository {
public:
    nonstd::optional<KeyContainers::UserInfo> findOne(
        const DB::ROTransactionPtr& tx, const KeyContainers::UsersInfoFilter& filter) override;
    void save(const DB::RWTransactionPtr& tx, const KeyContainers::UserInfo& info) override;

    std::map<Id, KeyContainers::UserInfo> infos;
};

}

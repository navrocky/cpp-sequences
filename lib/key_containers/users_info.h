#pragma once

#include <set>

#include <QDateTime>
#include <QString>

#include <lib/core/optional.hpp>
#include <lib/core/types.h>
#include <lib/db/connection.h>

namespace KeyContainers {

struct UserInfo {
    Id id;
    Id externalId;
    QString name;
    QString email;
    QDateTime createdAt;
    std::set<QString> groups;
    std::set<QString> roles;
};

bool operator==(const UserInfo& u1, const UserInfo& u2);

struct UsersInfoFilter {
    std::set<Id> ids;
    Id externalId;
    QString name;
    QString email;
};

class UsersInfoRepository {
public:
    virtual ~UsersInfoRepository() { }
    // virtual nonstd::optional<UserInfo> findById(const DB::ROTransactionPtr& tx, const Id& id) = 0;
    virtual nonstd::optional<UserInfo> findOne(const DB::ROTransactionPtr& tx, const UsersInfoFilter& filter) = 0;
    virtual void save(const DB::RWTransactionPtr& tx, const UserInfo& info) = 0;
};

}

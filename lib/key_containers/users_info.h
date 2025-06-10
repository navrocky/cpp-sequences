#pragma once

#include <optional>
#include <set>

#include <QDateTime>
#include <QString>

#include <lib/core/definitions.h>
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
    virtual std::optional<UserInfo> findById(const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const Id& id) = 0;
    virtual std::optional<UserInfo> findOne(
        const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const UsersInfoFilter& filter = {})
        = 0;
    virtual void save(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const UserInfo& info) = 0;
};

}

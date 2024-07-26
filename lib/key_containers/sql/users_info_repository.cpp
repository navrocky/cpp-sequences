#include "users_info_repository.h"

#include <QSqlRecord>

#include <lib/core/exception.h>

#include <lib/core/std_tools.h>
#include <lib/db/sql/builder.h>
#include <lib/db/sql/connection.h>
#include <lib/db/sql/tools.h>

using namespace DB::Sql;

namespace KeyContainers {
namespace Sql {

namespace {

UserInfo rowToUserInfo(const QSqlQuery& q)
{
    return {
        .id = getValueByName(q, "id").toString(),
        .externalId = getValueByName(q, "external_id").toString(),
        .name = getValueByName(q, "name").toString(),
        .email = getValueByName(q, "email").toString(),
        .createdAt = getValueByName(q, "created_at").toDateTime(),
        .groups = getValueByName(q, "groups").toString().split(",") >> toSet(),
        .roles = getValueByName(q, "roles").toString().split(",") >> toSet(),
    };
}

}

std::optional<UserInfo> UsersInfoRepository::findById(const DB::ROTransactionPtr& tx, const Id& id)
{
    return findOne(tx, { .ids = { id } });
}

std::optional<UserInfo> UsersInfoRepository::findOne(const DB::ROTransactionPtr& tx, const UsersInfoFilter& filter)
{
    auto b = select()->allFields()->fromTable("users_info");

    std::vector<ConditionPtr> conds;
    if (!filter.ids.empty()) {
        conds.push_back(in(ident("id"), filter.ids >> mapToVector([](auto v) { return value(v); })));
    }
    if (!filter.externalId.isEmpty()) {
        conds.push_back(eq(ident("external_id"), value(filter.externalId)));
    }
    if (!filter.name.isEmpty()) {
        conds.push_back(eq(ident("name"), value(filter.name)));
    }
    if (!filter.email.isEmpty()) {
        conds.push_back(eq(ident("email"), value(filter.email)));
    }

    b->where(combineWithAnd(conds));

    auto q = executeQuery(Connection::getSqlDatabase(tx), b);
    if (!q.next())
        return std::nullopt;
    return rowToUserInfo(q);
}

void UsersInfoRepository::save(const DB::RWTransactionPtr& tx, const UserInfo& info)
{
    executeQuery(Connection::getSqlDatabase(tx),
        insertInto("users_info")
            ->add("id", info.id)
            ->add("external_id", info.externalId)
            ->add("name", info.name)
            ->add("email", info.email)
            ->add("created_at", info.createdAt)
            ->add("groups", info.groups >> joinToString(","))
            ->add("roles", info.roles >> joinToString(","))
            ->onConflictUpdateAll("id"));
}

}
}

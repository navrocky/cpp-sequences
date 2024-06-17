#include "sql_key_containers_repository.h"

#include <QJsonDocument>
#include <QSqlQuery>

#include <lib/core/json_tools.h>
#include <lib/db/sql/builder.h>
#include <lib/db/sql/connection.h>
#include <lib/db/sql/tools.h>

using namespace DB::Sql;

namespace KeyContainers {

namespace {

KeyContainer rowToKeyContainer(const QSqlQuery& q)
{
    auto m = getValueByName(q, "metadata");
    QVariant metadata;
    if (!m.isNull()) {
        metadata = Core::Json::parseDocument(m.toString().toUtf8()).toVariant();
    }

    return {
        .id = getValueByName(q, "id").toString(),
        .name = getValueByName(q, "name").toString(),
        .alias = getValueByName(q, "alias").toString(),
        .userInfoId = getValueByName(q, "user_info_id").toString(),
        .createdAt = getValueByName(q, "created_at").toDateTime(),
        .group = getValueByName(q, "group_name").toString(),
        .metadata = metadata,
    };
}

}

std::vector<KeyContainer> SqlKeyContainersRepository::findAll(
    const DB::ROTransactionPtr& tx, const KeyContainersFilter& filter, const Paging& paging)
{
    std::vector<KeyContainer> result;
    auto b = select()->allFields()->fromTable("key_containers", "kc");

    std::vector<ConditionPtr> conds;
    if (!filter.alias.isEmpty()) {
        conds.push_back(eq(ident("alias", "kc"), value(filter.alias)));
    }
    if (!filter.ids.empty()) {
        conds.push_back(in(ident("id", "kc"), filter.ids >> mapToVector([](auto v) { return value(v); })));
    }
    if (!filter.groups.empty()) {
        conds.push_back(in(ident("group_name", "kc"), filter.groups >> mapToVector([](auto v) { return value(v); })));
    }
    if (!filter.idOrNameOrAlias.isEmpty()) {
        conds.push_back(combineWithOr({
            eq(ident("id", "kc"), value(filter.idOrNameOrAlias)),
            eq(ident("name", "kc"), value(filter.idOrNameOrAlias)),
            eq(ident("alias", "kc"), value(filter.idOrNameOrAlias)),
        }));
    }
    if (!filter.ownerExternalId.isEmpty()) {
        b->join("users_info", "ui", eq(ident("user_info_id", "kc"), ident("id", "ui")));
        conds.push_back(eq(ident("external_id", "ui"), value(filter.ownerExternalId)));
    }

    b->where(combineWithAnd(conds));

    applyPaging(b, paging);

    auto q = executeQuery(Connection::getSqlDatabase(tx), b);
    while (q.next()) {
        result.push_back(rowToKeyContainer(q));
    }
    return result;
}

void SqlKeyContainersRepository::save(const DB::RWTransactionPtr& tx, const KeyContainer& c)
{
    executeQuery(Connection::getSqlDatabase(tx),
        insertInto("key_containers")
            ->add("id", c.id)
            ->add("name", c.name)
            ->add("alias", c.alias)
            ->add("user_info_id", c.userInfoId)
            ->add("created_at", c.createdAt)
            ->add("group_name", c.group)
            ->add("metadata", QString::fromUtf8(QJsonDocument::fromVariant(c.metadata).toJson(QJsonDocument::Compact)))
            ->onConflictUpdateAll("id"));
}

}

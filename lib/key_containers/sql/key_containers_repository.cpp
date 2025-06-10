#include "key_containers_repository.h"

#include <QJsonDocument>
#include <QSqlQuery>

#include <lib/core/json_tools.h>
#include <lib/db/sql/builder.h>
#include <lib/db/sql/connection.h>
#include <lib/db/sql/tools.h>

using namespace DB::Sql;

namespace KeyContainers {
namespace Sql {

namespace {

const char* KEY_CONTAINERS_TABLE_NAME = "key_containers";

KeyContainer rowToKeyContainer(const QSqlQuery& q)
{
    auto m = getValueByName(q, "metadata");
    QVariant metadata;
    if (!m.isNull()) {
        metadata = Core::Json::parseDocument(m.toString().toUtf8()).toVariant();
    }

    auto keyType = getValueByName(q, "key_type").toString();

    return {
        .id = getValueByName(q, "id").toString(),
        .type = keyType.isEmpty() ? KeyType::PERSISTENT : keyTypeFromStr(keyType),
        .name = getValueByName(q, "name").toString(),
        .alias = getValueByName(q, "alias").toString(),
        .pin = getValueByName(q, "pin").toString(),
        .userInfoId = getValueByName(q, "user_info_id").toString(),
        .createdAt = getValueByName(q, "created_at").toDateTime(),
        .updatedAt = getValueByName(q, "updated_at").toDateTime(),
        .group = getValueByName(q, "group_name").toString(),
        .metadata = metadata,
    };
}

ConditionPtr filterCondition(const SelectBuilderPtr& b, const KeyContainersFilter& filter)
{
    std::vector<ConditionPtr> conds;
    if (!filter.name.isEmpty()) {
        conds.push_back(eq(ident("name", "kc"), value(filter.name)));
    }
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
    return combineWithAnd(conds);
}

}

size_t KeyContainersRepository::count(
    const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const KeyContainersFilter& filter)
{
    auto b = select()->count()->fromTable(KEY_CONTAINERS_TABLE_NAME, "kc");
    b->where(filterCondition(b, filter));

    auto q = executeQuery(ctx, Connection::getSqlDatabase(tx), b);
    if (!q.next())
        throw Core::InternalErrorException("<a263abca>");
    bool ok;
    auto v = q.value(0).toInt(&ok);
    if (!ok)
        throw Core::InternalErrorException("<9d6294e1>");
    return v;
}

std::vector<KeyContainer> KeyContainersRepository::findAll(
    const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const KeyContainersFilter& filter, const Paging& paging)
{
    std::vector<KeyContainer> result;
    auto b = select()->allFields()->fromTable(KEY_CONTAINERS_TABLE_NAME, "kc");

    b->where(filterCondition(b, filter));

    applyPaging(b, paging);

    auto q = executeQuery(ctx, Connection::getSqlDatabase(tx), b);
    while (q.next()) {
        result.push_back(rowToKeyContainer(q));
    }
    return result;
}

void KeyContainersRepository::save(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const KeyContainer& c)
{
    executeQuery(ctx, Connection::getSqlDatabase(tx),
        insertInto(KEY_CONTAINERS_TABLE_NAME)
            ->set("id", c.id)
            ->set("key_type", keyTypeToStr(c.type))
            ->set("name", c.name)
            ->set("alias", c.alias)
            ->set("pin", c.pin)
            ->set("user_info_id", c.userInfoId ? *c.userInfoId : QVariant())
            ->set("created_at", c.createdAt)
            ->set("updated_at", c.updatedAt)
            ->set("group_name", c.group)
            ->set("metadata", QString::fromUtf8(QJsonDocument::fromVariant(c.metadata).toJson(QJsonDocument::Compact)))
            ->onConflictUpdateAll("id"));
}

void KeyContainersRepository::remove(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const Id& id)
{
    executeQuery(
        ctx, Connection::getSqlDatabase(tx), deleteFrom(KEY_CONTAINERS_TABLE_NAME)->where(eq(ident("id"), value(id))));
}

}
}

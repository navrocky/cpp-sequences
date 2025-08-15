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
const char* FIELD_ID = "id";
const char* FIELD_KEY_TYPE = "key_type";
const char* FIELD_NAME = "name";
const char* FIELD_ALIAS = "alias";
const char* FIELD_PIN = "pin";
const char* FIELD_USER_INFO_ID = "user_info_id";
const char* FIELD_CREATED_AT = "created_at";
const char* FIELD_UPDATED_AT = "updated_at";
const char* FIELD_GROUP_NAME = "group_name";
const char* FIELD_METADATA = "metadata";
const char* FIELD_TWO_FACTOR_MODE = "two_factor_mode";

KeyContainer rowToKeyContainer(const QSqlQuery& q)
{
    auto m = getValueByName(q, FIELD_METADATA);
    QVariant metadata;
    if (!m.isNull()) {
        metadata = Core::Json::parseDocument(m.toString().toUtf8()).toVariant();
    }

    auto keyType = getValueByName(q, FIELD_KEY_TYPE).toString();
    auto twoFactorMode = getValueByName(q, FIELD_TWO_FACTOR_MODE).toString();

    return {
        .id = getValueByName(q, FIELD_ID).toString(),
        .type = keyType.isEmpty() ? KeyType::PERSISTENT : keyTypeFromStr(keyType),
        .name = getValueByName(q, FIELD_NAME).toString(),
        .alias = getValueByName(q, FIELD_ALIAS).toString(),
        .pin = getValueByName(q, FIELD_PIN).toString(),
        .userInfoId = getValueByName(q, FIELD_USER_INFO_ID).toString(),
        .createdAt = getValueByName(q, FIELD_CREATED_AT).toDateTime(),
        .updatedAt = getValueByName(q, FIELD_UPDATED_AT).toDateTime(),
        .group = getValueByName(q, FIELD_GROUP_NAME).toString(),
        .metadata = metadata,
        .twoFactorMode
        = twoFactorMode.isEmpty() ? KeyContainer::TwoFactorMode::DEFAULT : twoFactorModeFromStr(twoFactorMode),
    };
}

ConditionPtr filterCondition(const SelectBuilderPtr& b, const KeyContainersFilter& filter)
{
    std::vector<ConditionPtr> conds;
    if (!filter.name.isEmpty()) {
        conds.push_back(eq(ident(FIELD_NAME, "kc"), value(filter.name)));
    }
    if (!filter.alias.isEmpty()) {
        conds.push_back(eq(ident(FIELD_ALIAS, "kc"), value(filter.alias)));
    }
    if (!filter.ids.empty()) {
        conds.push_back(in(ident(FIELD_ID, "kc"), filter.ids >> mapToVector([](auto v) { return value(v); })));
    }
    if (!filter.groups.empty()) {
        conds.push_back(
            in(ident(FIELD_GROUP_NAME, "kc"), filter.groups >> mapToVector([](auto v) { return value(v); })));
    }
    if (!filter.idOrNameOrAlias.isEmpty()) {
        conds.push_back(combineWithOr({
            eq(ident(FIELD_ID, "kc"), value(filter.idOrNameOrAlias)),
            eq(ident(FIELD_NAME, "kc"), value(filter.idOrNameOrAlias)),
            eq(ident(FIELD_ALIAS, "kc"), value(filter.idOrNameOrAlias)),
        }));
    }
    if (!filter.ownerExternalId.isEmpty()) {
        b->join("users_info", "ui", eq(ident(FIELD_USER_INFO_ID, "kc"), ident(FIELD_ID, "ui")));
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
            ->set(FIELD_ID, c.id)
            ->set(FIELD_KEY_TYPE, keyTypeToStr(c.type))
            ->set(FIELD_NAME, c.name)
            ->set(FIELD_ALIAS, c.alias)
            ->set(FIELD_PIN, c.pin)
            ->set(FIELD_USER_INFO_ID, c.userInfoId ? *c.userInfoId : QVariant())
            ->set(FIELD_CREATED_AT, c.createdAt)
            ->set(FIELD_UPDATED_AT, c.updatedAt)
            ->set(FIELD_GROUP_NAME, c.group)
            ->set(FIELD_METADATA,
                QString::fromUtf8(QJsonDocument::fromVariant(c.metadata).toJson(QJsonDocument::Compact)))
            ->set(FIELD_TWO_FACTOR_MODE, twoFactorModeToStr(c.twoFactorMode))
            ->onConflictUpdateAll(FIELD_ID));
}

void KeyContainersRepository::remove(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const Id& id)
{
    executeQuery(ctx, Connection::getSqlDatabase(tx),
        deleteFrom(KEY_CONTAINERS_TABLE_NAME)->where(eq(ident(FIELD_ID), value(id))));
}

}
}

#include "builder.h"

#include <lib/core/std_tools.h>

namespace DB {
namespace Sql {

QString inQuotes(const QString& s) { return QString("\"%1\"").arg(s); }

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// InsertBuilder

InsertBuilder::InsertBuilder(const QString& tableName)
    : tableName(tableName)
{
}

InsertBuilderPtr InsertBuilder::set(const QString& columnName, const QVariant& value)
{
    columns.push_back(columnName);
    values.push_back(value);
    return sharedThis<InsertBuilder>();
}

InsertBuilderPtr InsertBuilder::onConflictUpdateAll(const QString& conflictTarget)
{
    onConflictUpdate = std::make_shared<OnConflictUpdateBuilder>()->conflictTarget(conflictTarget);
    for (size_t i = 0; i < columns.size(); i++) {
        onConflictUpdate->set(columns[i], value(values[i]));
    }
    return sharedThis<InsertBuilder>();
}

QString InsertBuilder::getSql() const
{
    QStringList sl;

    sl << "INSERT INTO";
    sl << inQuotes(tableName);
    sl << QString("(%1)").arg(columns >> mapToVector([](auto v) { return inQuotes(v); }) >> joinToString(", "));
    sl << "VALUES";
    sl << QString("(%1)").arg(std::vector<QString>(values.size(), "?") >> joinToString(", "));

    if (onConflictUpdate) {
        sl << onConflictUpdate->getSql();
    }

    return sl.join(" ");
}

std::vector<QVariant> InsertBuilder::getValues() const
{
    std::vector<QVariant> result;
    result += values;
    if (onConflictUpdate) {
        result += onConflictUpdate->getValues();
    }
    return result;
}

InsertBuilderPtr insertInto(const QString& tableName) { return std::make_shared<InsertBuilder>(tableName); }

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Raw

Raw::Raw(const QString& sql, const std::vector<QVariant>& values)
    : sql(sql)
    , values(values)
{
}

QString Raw::getSql() const { return sql; }

std::vector<QVariant> Raw::getValues() const { return values; }

std::shared_ptr<Raw> raw(const QString& sql, const std::vector<QVariant>& values)
{
    return std::make_shared<Raw>(sql, values);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// SelectBuilder

SelectBuilderPtr SelectBuilder::fromTable(const QString& tableName, const QString& alias)
{
    fromList.push_back(std::make_shared<FromTableSource>(tableName, alias));
    return sharedThis<SelectBuilder>();
}

SelectBuilderPtr SelectBuilder::allFields()
{
    fields.push_back(raw("*"));
    return sharedThis<SelectBuilder>();
}

SelectBuilderPtr SelectBuilder::field(const QString& name, const QString& alias)
{
    fields.push_back(alias.isEmpty() ? raw(inQuotes(name)) : raw(QString("%1 AS %2").arg(inQuotes(name), alias)));
    return sharedThis<SelectBuilder>();
}

SelectBuilderPtr SelectBuilder::count()
{
    fields.push_back(raw("count(*)"));
    return sharedThis<SelectBuilder>();
}

SelectBuilderPtr SelectBuilder::where(const ConditionPtr& condition)
{
    whereCondition = condition;
    return sharedThis<SelectBuilder>();
}

SelectBuilderPtr SelectBuilder::join(const QString& tableName, const QString& alias, const ConditionPtr& cond)
{
    joins.push_back(std::make_shared<JoinBuilder>(tableName, alias, cond));
    return sharedThis<SelectBuilder>();
}

SelectBuilderPtr SelectBuilder::limit(int v)
{
    limit_ = v;
    return sharedThis<SelectBuilder>();
}

SelectBuilderPtr SelectBuilder::offset(int v)
{
    offset_ = v;
    return sharedThis<SelectBuilder>();
}

QString SelectBuilder::getSql() const
{
    if (fields.empty())
        throw Core::InternalErrorException("<cbb399c9> Fields list is empty");
    if (fromList.empty())
        throw Core::InternalErrorException("<8820389b> From list is empty");

    QStringList sl;
    sl << "SELECT";
    sl << (fields >> mapToVector([](const SelectionFieldPtr& f) { return f->getSql(); }) >> joinToString(", "));
    sl << "FROM";
    sl << (fromList >> mapToVector([](const FromSourcePtr& f) { return f->getSql(); }) >> joinToString(", "));

    for (const auto& j : joins) {
        sl << j->getSql();
    }

    if (whereCondition) {
        auto whereSql = whereCondition->getSql();
        if (!whereSql.isEmpty()) {
            sl << "WHERE";
            sl << whereCondition->getSql();
        }
    }

    if (limit_ > 0) {
        sl << "LIMIT" << QString::number(limit_);
    }

    if (offset_ > 0) {
        sl << "OFFSET" << QString::number(offset_);
    }

    return sl.join(" ");
}

std::vector<QVariant> SelectBuilder::getValues() const
{
    std::vector<QVariant> result;
    for (const auto& f : fields) {
        result += f->getValues();
    }
    for (const auto& f : fromList) {
        result += f->getValues();
    }
    for (const auto& j : joins) {
        result += j->getValues();
    }
    if (whereCondition) {
        result += whereCondition->getValues();
    }
    return result;
}

SelectBuilderPtr select() { return std::make_shared<SelectBuilder>(); }

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FromTableSource

FromTableSource::FromTableSource(const QString& name, const QString& alias)
    : name(name)
    , alias(alias)
{
}

QString FromTableSource::getSql() const
{
    QString result = inQuotes(name);
    if (!alias.isEmpty())
        result += " " + alias;
    return result;
}

std::vector<QVariant> FromTableSource::getValues() const { return {}; }

Value::Value(const QVariant& value)
    : value(value)
{
}
QString Value::getSql() const { return "?"; }

std::vector<QVariant> Value::getValues() const { return { value }; }

ValuePtr value(const QVariant& value) { return std::make_shared<Value>(value); }

BinaryOperationCondition::BinaryOperationCondition(
    const QString& op, bool useParentheses, const std::vector<ConditionPtr>& args)
    : op(op)
    , useParentheses(useParentheses)
    , args(args)
{
}

QString BinaryOperationCondition::getSql() const
{
    auto s = args >> mapToVector([](auto a) { return a->getSql(); }) >> joinToString(QString(" %1 ").arg(op));
    if (s.isEmpty())
        return s;
    if (useParentheses && args.size() > 1)
        s = "(" + s + ")";
    return s;
}

std::vector<QVariant> BinaryOperationCondition::getValues() const
{
    std::vector<QVariant> result;
    for (const auto& arg : args) {
        result += arg->getValues();
    }
    return result;
}

ConditionPtr eq(const ConditionPtr& left, const ConditionPtr& right)
{
    return std::make_shared<BinaryOperationCondition>("=", false, std::vector<ConditionPtr> { left, right });
}

ConditionPtr ident(const QString& value, const QString& alias)
{
    if (alias.isEmpty())
        return raw(inQuotes(value));
    else
        return raw(alias + "." + inQuotes(value));
}

ConditionPtr combineWithAnd(const std::vector<ConditionPtr>& conditions)
{
    return std::make_shared<BinaryOperationCondition>("AND", true, conditions);
}

ConditionPtr combineWithOr(const std::vector<ConditionPtr>& conditions)
{
    return std::make_shared<BinaryOperationCondition>("OR", true, conditions);
}

ConditionPtr in(const ConditionPtr& value, const std::vector<ValuePtr>& set)
{
    return std::make_shared<InOperationCondition>(value, set);
}

InOperationCondition::InOperationCondition(const ConditionPtr& value, const std::vector<ValuePtr>& set)
    : value(value)
    , set(set)
{
}

QString InOperationCondition::getSql() const
{
    return QString("%1 IN (%2)").arg(value->getSql(), set >> mapToVector([](auto v) {
        return v->getSql();
    }) >> joinToString(", "));
}

std::vector<QVariant> InOperationCondition::getValues() const
{
    std::vector<QVariant> result;
    for (const auto& v : set) {
        result += v->getValues();
    }
    return result;
}

OnConflictUpdateBuilderPtr OnConflictUpdateBuilder::conflictTarget(const QString& v)
{
    conflictTarget_ = v;
    return sharedThis<OnConflictUpdateBuilder>();
}

OnConflictUpdateBuilderPtr OnConflictUpdateBuilder::set(const QString& columnName, const BuilderPtr& expression)
{
    setRecords.push_back({ .columnName = columnName, .expression = expression });
    return sharedThis<OnConflictUpdateBuilder>();
}

QString OnConflictUpdateBuilder::getSql() const
{
    QStringList sl;
    sl << "ON CONFLICT";
    if (!conflictTarget_.isEmpty())
        sl << QString("(%1)").arg(inQuotes(conflictTarget_));
    sl << "DO UPDATE SET";
    sl << (setRecords >> mapToVector([](const SetRecord& r) {
        return QString("%1 = %2").arg(inQuotes(r.columnName), r.expression->getSql());
    }) >> joinToString(", "));
    return sl.join(" ");
}

std::vector<QVariant> OnConflictUpdateBuilder::getValues() const
{
    std::vector<QVariant> result;
    for (const auto& r : setRecords) {
        result += r.expression->getValues();
    }
    return result;
}

JoinBuilder::JoinBuilder(const QString& tableName, const QString& alias, const ConditionPtr& onCondition)
    : tableName(tableName)
    , alias(alias)
    , onCondition(onCondition)
{
}

QString JoinBuilder::getSql() const
{
    QStringList sl;
    sl << "JOIN";
    sl << inQuotes(tableName) << alias;
    sl << "ON";
    sl << onCondition->getSql();
    return sl.join(" ");
}

std::vector<QVariant> JoinBuilder::getValues() const { return onCondition->getValues(); }

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

DeleteFromBuilderPtr deleteFrom(const QString& tableName) { return std::make_shared<DeleteFromBuilder>(tableName); }

DeleteFromBuilder::DeleteFromBuilder(const QString& tableName)
    : tableName(tableName)
{
}

SelectBuilderPtr DeleteFromBuilder::where(const ConditionPtr& condition)
{
    whereCondition = condition;
    return sharedThis<SelectBuilder>();
}

QString DeleteFromBuilder::getSql() const
{
    QStringList sl;
    sl << "DELETE FROM" << tableName;
    if (whereCondition) {
        auto whereSql = whereCondition->getSql();
        if (!whereSql.isEmpty()) {
            sl << "WHERE";
            sl << whereCondition->getSql();
        }
    }
    return sl.join(" ");
}

std::vector<QVariant> DeleteFromBuilder::getValues() const
{
    std::vector<QVariant> result;
    if (whereCondition) {
        result += whereCondition->getValues();
    }
    return result;
}

}
}

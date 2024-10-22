#pragma once

#include <memory>
#include <vector>

#include <QString>
#include <QVariant>

namespace DB {
namespace Sql {

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class Builder : public std::enable_shared_from_this<Builder> {
public:
    virtual ~Builder() { }
    virtual QString getSql() const = 0;
    virtual std::vector<QVariant> getValues() const = 0;

protected:
    template <typename T>
    std::shared_ptr<T> sharedThis()
    {
        return std::static_pointer_cast<T>(shared_from_this());
    }
};

using BuilderPtr = std::shared_ptr<Builder>;

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class OnConflictUpdateBuilder;
using OnConflictUpdateBuilderPtr = std::shared_ptr<OnConflictUpdateBuilder>;
class OnConflictUpdateBuilder : public Builder {
public:
    OnConflictUpdateBuilderPtr conflictTarget(const QString& v);
    OnConflictUpdateBuilderPtr set(const QString& columnName, const BuilderPtr& expression);

    QString getSql() const override;
    std::vector<QVariant> getValues() const override;

private:
    struct SetRecord {
        QString columnName;
        BuilderPtr expression;
    };
    QString conflictTarget_;
    std::vector<SetRecord> setRecords;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class InsertBuilder;
using InsertBuilderPtr = std::shared_ptr<InsertBuilder>;
class InsertBuilder : public Builder {
public:
    InsertBuilder(const QString& tableName);
    InsertBuilderPtr set(const QString& columnName, const QVariant& value);
    InsertBuilderPtr onConflictUpdateAll(const QString& conflictTarget = QString());

    QString getSql() const override;
    std::vector<QVariant> getValues() const override;

private:
    QString tableName;
    std::vector<QString> columns;
    std::vector<QVariant> values;
    OnConflictUpdateBuilderPtr onConflictUpdate;
};

InsertBuilderPtr insertInto(const QString& tableName);

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class SelectionField : public Builder { };
using SelectionFieldPtr = std::shared_ptr<SelectionField>;

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class Condition : public Builder { };
using ConditionPtr = std::shared_ptr<Condition>;

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class FromSource : public Builder { };
using FromSourcePtr = std::shared_ptr<FromSource>;

class FromTableSource : public FromSource {
public:
    FromTableSource(const QString& name, const QString& alias);
    QString getSql() const override;
    std::vector<QVariant> getValues() const override;

private:
    QString name;
    QString alias;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class Raw : public SelectionField, public FromSource, public Condition {
public:
    Raw(const QString& sql, const std::vector<QVariant>& values);
    QString getSql() const override;
    std::vector<QVariant> getValues() const override;

private:
    QString sql;
    std::vector<QVariant> values;
};

std::shared_ptr<Raw> raw(const QString& sql, const std::vector<QVariant>& values = {});

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class Value;
using ValuePtr = std::shared_ptr<Value>;
class Value : public Condition {
public:
    Value(const QVariant& value);
    QString getSql() const override;
    std::vector<QVariant> getValues() const override;

private:
    QVariant value;
};

ValuePtr value(const QVariant& value);
ConditionPtr ident(const QString& value, const QString& alias = QString());

class BinaryOperationCondition : public Condition {
public:
    BinaryOperationCondition(const QString& op, bool useParentheses, const std::vector<ConditionPtr>& args);

    QString getSql() const override;
    std::vector<QVariant> getValues() const override;

private:
    QString op;
    bool useParentheses;
    std::vector<ConditionPtr> args;
};

class InOperationCondition : public Condition {
public:
    InOperationCondition(const ConditionPtr& value, const std::vector<ValuePtr>& set);

    QString getSql() const override;
    std::vector<QVariant> getValues() const override;

private:
    ConditionPtr value;
    std::vector<ValuePtr> set;
};

ConditionPtr eq(const ConditionPtr& left, const ConditionPtr& right);

// FIXME: not working
// inline ConditionPtr operator==(const ConditionPtr& left, const ConditionPtr& right) { return eq(left, right); }

ConditionPtr in(const ConditionPtr& value, const std::vector<ValuePtr>& set);
ConditionPtr combineWithAnd(const std::vector<ConditionPtr>& conditions);
ConditionPtr combineWithOr(const std::vector<ConditionPtr>& conditions);

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class JoinBuilder;
using JoinBuilderPtr = std::shared_ptr<JoinBuilder>;
class JoinBuilder : public Builder {
public:
    JoinBuilder(const QString& tableName, const QString& alias, const ConditionPtr& on);

    QString getSql() const override;
    std::vector<QVariant> getValues() const override;

private:
    QString tableName;
    QString alias;
    ConditionPtr onCondition;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class SelectBuilder;
using SelectBuilderPtr = std::shared_ptr<SelectBuilder>;

class SelectBuilder : public Builder {
public:
    SelectBuilderPtr fromTable(const QString& tableName, const QString& alias = QString());
    SelectBuilderPtr allFields();
    SelectBuilderPtr field(const QString& name, const QString& alias = QString());
    SelectBuilderPtr count();
    SelectBuilderPtr where(const ConditionPtr& condition);
    SelectBuilderPtr join(const QString& tableName, const QString& alias, const ConditionPtr& cond);
    SelectBuilderPtr limit(int v);
    SelectBuilderPtr offset(int v);

    QString getSql() const override;
    std::vector<QVariant> getValues() const override;

private:
    std::vector<FromSourcePtr> fromList;
    std::vector<SelectionFieldPtr> fields;
    ConditionPtr whereCondition;
    std::vector<JoinBuilderPtr> joins;
    int limit_;
    int offset_;
};

SelectBuilderPtr select();

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class DeleteFromBuilder;
using DeleteFromBuilderPtr = std::shared_ptr<DeleteFromBuilder>;

class DeleteFromBuilder : public Builder {
public:
    DeleteFromBuilder(const QString& tableName);

    SelectBuilderPtr where(const ConditionPtr& condition);

    QString getSql() const override;
    std::vector<QVariant> getValues() const override;

private:
    QString tableName;
    ConditionPtr whereCondition;
};

DeleteFromBuilderPtr deleteFrom(const QString& tableName);
}
}

#pragma once

#include <functional>

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

#include <lib/core/definitions.h>
#include <lib/core/exception.h>
#include <lib/core/paging.h>

#include "builder.h"

namespace DB {
namespace Sql {

class Exception : public Core::InternalErrorException {
public:
    Exception(const QString& message, const QSqlError& e);
};

void checkQueryResult(QSqlQuery q);
void checkDatabaseResult(const QSqlDatabase& db);
void runWithTransaction(QSqlDatabase& db, const std::function<void()>& body);

QSqlQuery executeQuery(const ContextPtr& ctx, const QSqlDatabase& db, const BuilderPtr& b);

template <typename Mapper, typename Result = typename std::invoke_result<Mapper, const QSqlQuery&>::type>
std::optional<Result> getOneFromQuery(QSqlQuery& q, const Mapper& mapper)
{
    if (!q.next())
        return std::nullopt;
    return mapper(q);
}

template <typename Mapper, typename Result = typename std::invoke_result<Mapper, const QSqlQuery&>::type>
std::optional<Result> executeQueryAndGetOne(
    const ContextPtr& ctx, const QSqlDatabase& db, const BuilderPtr& b, const Mapper& mapper)
{
    auto q = executeQuery(ctx, db, b);
    return getOneFromQuery(q, mapper);
}

QSqlQuery executeQueryAndGetOne(const QSqlDatabase& db, const BuilderPtr& b);

QVariant getValueByName(const QSqlQuery& q, const QString& name);

void applyPaging(const SelectBuilderPtr& b, const Paging& paging);
}
}

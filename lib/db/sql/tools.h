#pragma once

#include <functional>

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

#include <lib/core/exception.h>
#include <lib/core/types.h>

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

QSqlQuery executeQuery(const QSqlDatabase& db, const BuilderPtr& b);

QVariant getValueByName(const QSqlQuery& q, const QString& name);

void applyPaging(const SelectBuilderPtr& b, const Paging& paging);
}
}

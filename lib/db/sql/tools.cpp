#include "tools.h"

#include <QLoggingCategory>
#include <QSqlRecord>

#include <lib/core/context.h>

static QLoggingCategory logger("DB::Sql::Tools");

namespace DB {
namespace Sql {

void checkQueryResult(QSqlQuery q)
{
    if (q.lastError().isValid()) {
        throw Exception("<e64b2980> Query error", q.lastError());
    }
}

void checkDatabaseResult(const QSqlDatabase& db)
{
    if (db.lastError().isValid()) {
        throw Exception("<5a4dab79> Db error", db.lastError());
    }
}

void runWithTransaction(QSqlDatabase& db, const std::function<void()>& body)
{
    db.transaction();
    checkDatabaseResult(db);
    try {
        body();
        db.commit();
        checkDatabaseResult(db);
    } catch (...) {
        db.rollback();
        checkDatabaseResult(db);
        throw;
    }
}

Exception::Exception(const QString& message, const QSqlError& e)
    : Core::InternalErrorException(QString("%1: %2").arg(message, e.text()))
{
}

QSqlQuery executeQuery(const ContextPtr& ctx, const QSqlDatabase& db, const BuilderPtr& b)
{
    QSqlQuery q(db);

    auto sql = b->getSql();
    auto values = b->getValues();
    if (logger.isDebugEnabled()) {
        qCDebug(logger).noquote() << ctx << "<644c50c1> Execute SQL query:" << sql << ", values:" << values;
    }

    q.prepare(sql);
    for (const auto& v : values) {
        q.addBindValue(v);
    };
    if (!q.exec())
        checkQueryResult(q);
    return q;
}

QVariant getValueByName(const QSqlQuery& q, const QString& name)
{
    int i = q.record().indexOf(name);
    if (i < 0)
        throw Core::InternalErrorException(QString("<383eb96b> Field \"%1\" not found in selected row").arg(name));
    return q.value(i);
}

void applyPaging(const SelectBuilderPtr& b, const Paging& paging)
{
    if (paging.from > 0) {
        b->offset(paging.from);
    }
    if (paging.limit > 0) {
        b->limit(paging.limit);
    }
}
}
}

#include "sql_log_backend.h"

#include <lib/db/connection.h>
#include <lib/db/sql/builder.h>
#include <lib/db/sql/connection.h>
#include <lib/db/sql/tools.h>

using namespace Core;
using namespace DB::Sql;

namespace Audit {

SqlLogBackend::SqlLogBackend(Opts&& opts)
    : opts(std::move(opts))
{
}

void SqlLogBackend::logAction(const ContextPtr& ctx, const Action& action)
{
    DB::runWithRWTransaction(opts.dbConnection, [&](auto tx) {
        QByteArray dataJson;
        if (!action.data.isEmpty()) {
            dataJson = QJsonDocument::fromVariant(action.data).toJson(QJsonDocument::JsonFormat::Compact);
        }
        auto b = insertInto(opts.tableName)
                     ->set("id", action.id)
                     ->set("kind", action.kind)
                     ->set("user_uid", action.userId)
                     ->set("user_login", action.userLogin)
                     ->set("created_at", action.createdAt)
                     ->set("extra", QString::fromUtf8(dataJson));

        executeQuery(Connection::getSqlDatabase(tx), b);
    });
}

}

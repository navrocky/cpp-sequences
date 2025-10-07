#include "sql_log_backend.h"

#include <lib/core/logger.h>
#include <lib/db/connection.h>
#include <lib/db/sql/builder.h>
#include <lib/db/sql/connection.h>
#include <lib/db/sql/tools.h>

using namespace Core;
using namespace DB::Sql;

CLASS_LOGGER(Audit::SqlLogBackend)

namespace Audit {

SqlLogBackend::SqlLogBackend(Opts&& opts)
    : opts_(std::move(opts))
{
    Core::logInit(log, "<390f91ee>",
        {
            LOG_VAR(opts_.tableName),
        });
}

void SqlLogBackend::logAction(const ContextPtr& ctx, const Action& action)
{
    DB::runWithRWTransaction(opts_.dbConnection, [&](auto tx) {
        QByteArray dataJson;
        if (!action.data.isEmpty()) {
            dataJson = QJsonDocument::fromVariant(action.data).toJson(QJsonDocument::JsonFormat::Compact);
        }
        auto b = insertInto(opts_.tableName)
                     ->set("id", action.id)
                     ->set("kind", action.name)
                     ->set("user_uid", action.userId)
                     ->set("user_login", action.userLogin)
                     ->set("created_at", action.createdAt)
                     ->set("extra", QString::fromUtf8(dataJson));

        executeQuery(ctx, Connection::getSqlDatabase(tx), b);
    });
}

}

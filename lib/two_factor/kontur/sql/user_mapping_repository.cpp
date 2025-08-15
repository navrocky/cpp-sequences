#include "user_mapping_repository.h"

#include <lib/core/exception.h>

#include <lib/db/sql/builder.h>
#include <lib/db/sql/connection.h>
#include <lib/db/sql/tools.h>

using namespace DB::Sql;

namespace TwoFactor {
namespace Kontur {
namespace Sql {

namespace {

static const char* TABLE_NAME = "two_fa_kontur_user_mapping";

static const char* FIELD_LOCAL_USER_ID = "local_user_id";
static const char* FIELD_KONTUR_USER_ID = "kontur_user_id";

Id rowToKonturUserId(const QSqlQuery& q) { return getValueByName(q, FIELD_KONTUR_USER_ID).toString(); }

}

void UserMappingRepository::saveKonturUserId(
    const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const Id& localUserId, const Id& konturUserId)
{
    executeQuery(ctx, Connection::getSqlDatabase(tx),
        insertInto(TABLE_NAME)
            ->set(FIELD_LOCAL_USER_ID, localUserId)
            ->set(FIELD_KONTUR_USER_ID, konturUserId)
            ->onConflictUpdateAll(FIELD_LOCAL_USER_ID));
}

std::optional<Id> UserMappingRepository::findKonturUserId(
    const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const Id& localUserId)
{
    // std::vector<KeyContainerFile> result;
    auto b = select()
                 ->allFields()
                 ->fromTable(TABLE_NAME)
                 ->where(eq(ident(FIELD_LOCAL_USER_ID), value(localUserId)))
                 ->limit(1);
    return executeQueryAndGetOne(ctx, Connection::getSqlDatabase(tx), b, &rowToKonturUserId);
}

}
}
}

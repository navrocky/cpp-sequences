#include "cert_meta_repository.h"

#include <QSqlQuery>

#include <lib/core/variant_tools.h>
#include <lib/db/sql/builder.h>
#include <lib/db/sql/connection.h>
#include <lib/db/sql/tools.h>

using namespace Core;
using namespace DB::Sql;

namespace CpDss {
namespace Sql {

namespace {
static const char* TABLE_NAME = "cp_dss_cert_meta";

static const char* FIELD_CONTAINER_ID = "container_id";
static const char* FIELD_DSS_ID = "dss_id";

CertMeta rowToCertMeta(const QSqlQuery& q)
{
    return {
        .containerId = getValueByName(q, FIELD_CONTAINER_ID) >> as<Id>(),
        .dssId = getValueByName(q, FIELD_DSS_ID) >> as<IntID>(),
    };
}

}

std::optional<CertMeta> CertMetaRepository::find(const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const Id& id)
{
    auto b = select()->allFields()->fromTable(TABLE_NAME)->where(eq(ident(FIELD_CONTAINER_ID), value(id)))->limit(1);
    return executeQueryAndGetOne(ctx, Connection::getSqlDatabase(tx), b, rowToCertMeta);
}

bool CertMetaRepository::existsByDssID(const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const IntID& id)
{
    auto q = executeQuery(ctx, Connection::getSqlDatabase(tx),
        select()
            ->field(FIELD_CONTAINER_ID)
            ->fromTable(TABLE_NAME)
            ->where(eq(ident(FIELD_DSS_ID), value(id)))
            ->limit(1));
    return q.next();
}

std::optional<CertMeta> CertMetaRepository::findByDssID(
    const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const IntID& id)
{
    return executeQueryAndGetOne(ctx, Connection::getSqlDatabase(tx),
        select()->allFields()->fromTable(TABLE_NAME)->where(eq(ident(FIELD_DSS_ID), value(id)))->limit(1),
        rowToCertMeta);
}

void CertMetaRepository::save(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const CertMeta& meta)
{
    executeQuery(ctx, Connection::getSqlDatabase(tx),
        insertInto(TABLE_NAME)
            ->set(FIELD_CONTAINER_ID, meta.containerId)
            ->set(FIELD_DSS_ID, meta.dssId)
            ->onConflictUpdateAll(FIELD_CONTAINER_ID));
}

}
}

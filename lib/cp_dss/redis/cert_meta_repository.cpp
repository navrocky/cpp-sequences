#include "cert_meta_repository.h"

#include <lib/db/redis/connection.h>
#include <lib/db/redis/executor.h>
#include <lib/db/redis/tools.h>

using namespace std;
using namespace DB::Redis;
using namespace Core;

namespace CpDss {
namespace Redis {

namespace {
static const char* COLLECTION_NAME = "cp_dss_cert_meta";

static const char* FIELD_CONTAINER_ID = "container_id";
static const char* FIELD_DSS_ID = "dss_id";

CommandPtr cmdGetCertMeta(const Id& id)
{
    return cmdGetEntity(COLLECTION_NAME, id, { FIELD_CONTAINER_ID, FIELD_DSS_ID });
}

optional<CertMeta> rowToCertMeta(const QVariant& row)
{
    auto r = row >> as<QVariantList>();

    auto idVar = r[0];
    if (!idVar.isValid())
        return nullopt;

    return CertMeta {
        .containerId = idVar >> as<QString>(),
        .dssId = r[1] >> as<IntID>(),
    };
}

void addRemoveCommands(const DB::RWTransactionPtr& tx, const CertMeta& meta, vector<CommandPtr>& commands)
{
    commands.push_back(cmdDeleteEntity(COLLECTION_NAME, meta.containerId));
    commands.push_back(
        cmdRemoveFromIndex(COLLECTION_NAME, meta.containerId, FIELD_DSS_ID, QString::number(meta.dssId)));
}

}

std::optional<CertMeta> CertMetaRepository::find(const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const Id& id)
{
    auto executor = Connection::getExecutor(tx);
    return loadEntity<CertMeta>(ctx, executor, COLLECTION_NAME, &cmdGetCertMeta, &rowToCertMeta, id);
}

bool CertMetaRepository::existsByDssID(const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const IntID& id)
{
    auto executor = Connection::getExecutor(tx);
    optional<IdSet> ids;
    intersectIdsByIndexValue(ctx, executor, ids, COLLECTION_NAME, FIELD_DSS_ID, QString::number(id));
    return ids.has_value() && !ids.value().empty();
}

std::optional<CertMeta> CertMetaRepository::findByDssID(
    const ContextPtr& ctx, const DB::ROTransactionPtr& tx, const IntID& id)
{
    auto executor = Connection::getExecutor(tx);
    optional<IdSet> ids;
    intersectIdsByIndexValue(ctx, executor, ids, COLLECTION_NAME, FIELD_DSS_ID, QString::number(id));
    if (!ids.has_value() || ids.value().empty())
        return nullopt;
    return loadEntity<CertMeta>(ctx, executor, COLLECTION_NAME, &cmdGetCertMeta, &rowToCertMeta, ids.value() >> first());
}

void CertMetaRepository::save(const ContextPtr& ctx, const DB::RWTransactionPtr& tx, const CertMeta& meta)
{
    auto executor = Connection::getExecutor(tx);

    auto containerId = meta.containerId.toStdString();
    auto dssId = meta.dssId;

    auto key = createEntityKey(COLLECTION_NAME, meta.containerId);

    vector<CommandPtr> commands;

    auto oldMeta = loadEntity<CertMeta>(ctx, executor, COLLECTION_NAME, &cmdGetCertMeta, &rowToCertMeta, meta.containerId);
    if (oldMeta)
        addRemoveCommands(tx, *oldMeta, commands);

    commands.push_back(
        cmd("HSET %s %s %s %s %d", key.c_str(), FIELD_CONTAINER_ID, containerId.c_str(), FIELD_DSS_ID, dssId));
    commands.push_back(cmdAddToIndex(COLLECTION_NAME, meta.containerId, FIELD_DSS_ID, QString::number(dssId)));

    executor->execCommandsAndCheckForError(ctx, commands);
}
}

}

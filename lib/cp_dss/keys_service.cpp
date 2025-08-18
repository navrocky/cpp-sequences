#include "keys_service.h"

#include <QTranslator>

#include <lib/crypto/cp_dss.h>
#include <lib/crypto/provider.h>
#include <lib/crypto/tools.h>
#include <lib/db/connection.h>
#include <lib/key_containers/key_containers.h>
#include <lib/two_factor/service.h>

#include "cert_meta_repository.h"
#include "tools.h"

namespace CpDss {

KeysService::KeysService(Opts&& opts)
    : opts(std::move(opts))
{
}

Promise<QByteArray> KeysService::getAgreeKey(const ContextPtr& ctx, const IntID& certificateId, const QByteArray& mask,
    const QByteArray& publicKeyInfo, const QByteArray& ukm)
{
    auto containerId = DB::runWithROTransaction(opts.dbConnection.as_nullable(), [&](auto tx) {
        auto certMeta = opts.certMetaRepo->findByDssID(ctx, tx, certificateId) >> valueOrThrow([&]() {
            return Core::NotFoundException(QString("<2ae70993> Certificate not found by id=%1").arg(certificateId));
        });
        return certMeta.containerId;
    });

    Crypto::addCertInfoAuditAttrs(ctx, opts.cryptoProvider->getCertInfoFetcher(), containerId);

    checkTwoFactor(ctx, opts, "Выработка ключа согласования (CP DSS)", containerId);

    return opts.cryptoProvider->getCpDss()->generateAgreeKey(ctx, containerId, mask, publicKeyInfo, ukm);
}

}

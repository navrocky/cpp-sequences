#include "documents_service.h"

#include <lib/app/services/sign_metrics_service.h>
#include <lib/audit/common_attrs.h>
#include <lib/audit/log.h>
#include <lib/core/exception.h>
#include <lib/core/qstring_tools.h>
#include <lib/core/qvariant_walker.h>
#include <lib/core/std_tools.h>
#include <lib/core/variant_tools.h>
#include <lib/crypto/digest.h>
#include <lib/crypto/provider.h>
#include <lib/crypto/signer.h>
#include <lib/db/connection.h>
#include <lib/key_containers/key_containers.h>
#include <lib/two_factor/service.h>

#include "cert_meta_repository.h"
#include "tools.h"

namespace CpDss {

AUDIT_DEFINE_ATTR(SIGN_HASH, "Подпись хэш", Audit::AttrType::BOOL)

DocumentsService::DocumentsService(Opts&& opts)
    : opts(std::move(opts))
{
}

QByteArray DocumentsService::processDocument(const ContextPtr& ctx, const Document& document)
{
    if (document.signature.has_value()) {
        return signDocument(ctx, document);
    } else {
        throw Core::InternalErrorException("<829633bf> Unsupported operation on document");
    }
}

QByteArray DocumentsService::signDocument(const ContextPtr& ctx, const Document& document)
{
    auto signParams = document.signature.value();

    if (signParams.type != SignatureType::GOST3410)
        throw Core::IllegalArgumentException(
            QString("<a5d478b4> Unsupported type of signature: %1").arg((int)signParams.type));

    auto containerId = DB::runWithROTransaction(opts.dbConnection.as_nullable(), [&](auto tx) {
        auto certMeta = opts.certMetaRepo->findByDssID(ctx, tx, signParams.certificateId) >> valueOrThrow([&]() {
            return Core::NotFoundException(
                QString("<8314a360> Certificate not found by id=%1").arg(signParams.certificateId));
        });
        return certMeta.containerId;
    });

    auto signer = opts.cryptoProvider->getSigner();

    Core::QVariantWalker w(signParams.parameters);

    auto signHash = w["Hash"].optional<QString>("false") >> toBool();

    auto nameOrAliasOrId = containerId;
    auto kc = opts.keyContainersService->findById(ctx, containerId);
    if (kc) {
        if (!kc->alias.isEmpty())
            nameOrAliasOrId = kc->alias;
        else if (!kc->name.isEmpty())
            nameOrAliasOrId = kc->name;
    }

    checkTwoFactor(ctx, opts, signHash ? "Подпись хэш документа (CP DSS)" : "Sign document (CP DSS)", nameOrAliasOrId);

    QByteArray hash = signHash
        ? document.content
        : opts.cryptoProvider->getDigest()->calc(ctx, Crypto::Digest::Algorithm::GOST_3411_2012_256, document.content);

    Audit::addAttrsToContext(ctx,
        {
            AUDIT_ATTR(Audit::CommonAttrs::CERT_ID_ATTR, containerId),
            AUDIT_ATTR(Audit::CommonAttrs::CERT_NAME_ALIAS_ID_ATTR, nameOrAliasOrId),
            AUDIT_ATTR(SIGN_HASH_ATTR, signHash),
            AUDIT_ATTR(Audit::CommonAttrs::DIGEST_ATTR, QString(hash.toBase64())),
            AUDIT_ATTR(Audit::CommonAttrs::DIGEST_HEX_ATTR, QString(hash.toHex())),
        });

    try {
        if (signHash) {
            return signer->signHash(ctx, document.content, containerId, { .reverseSignature = false });
        } else {
            return signer->sign(ctx, document.content, containerId, { .reverseSignature = false });
        }
    } catch (const std::exception&) {
        opts.signMetricsService->recordSignError(ctx, nameOrAliasOrId);
        throw;
    }
}

}

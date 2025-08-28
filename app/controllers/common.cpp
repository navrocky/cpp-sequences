#include "common.h"

#include <lib/audit/common_attrs.h>
#include <lib/audit/log.h>
#include <lib/core/context.h>
#include <lib/key_containers/key_containers.h>
#include <lib/two_factor/service.h>

void addDigestAuditAttrs(const ContextPtr& ctx, const Crypto::Data& digest)
{
    if (ctx->skipAuditLog)
        return;
    Audit::addAttrsToContext(ctx,
        {
            AUDIT_ATTR(Audit::CommonAttrs::DIGEST_HEX_ATTR, QString(digest.toHex())),
            AUDIT_ATTR(Audit::CommonAttrs::DIGEST_ATTR, QString(digest.toBase64())),
        });
}

void checkTwoFactor(const ContextPtr& ctx, const KeyContainers::KeyContainersServiceNNPtr& keyContainersService,
    const TwoFactor::ServicePtr& twoFactorService, const QString& operation, const QString& nameOrAliasOrId)
{
    if (twoFactorService) {
        auto kc = keyContainersService->findByNameOrAliasOrId(ctx, nameOrAliasOrId);
        if (kc)
            twoFactorService->verificationRequestAndThrow(ctx, kc->twoFactorMode, { .operation = operation });
    }
}

void addKeyInfoAuditAttrs(const ContextPtr& ctx, const KeyContainers::KeyContainersServiceNNPtr& keyContainersService,
    const QString& certIdOrNameOrAlias)
{
    if (ctx->skipAuditLog)
        return;
    auto kc = keyContainersService->findByNameOrAliasOrId(ctx, certIdOrNameOrAlias);
    if (kc)
        Audit::addAttrsToContext(ctx,
            {
                AUDIT_ATTR(Audit::CommonAttrs::CERT_ID_ATTR, kc->id),
                AUDIT_ATTR(Audit::CommonAttrs::CERT_NAME_ATTR, kc->name),
            });
}

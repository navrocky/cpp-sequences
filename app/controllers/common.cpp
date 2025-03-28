#include "common.h"

#include <lib/audit/common_attrs.h>
#include <lib/audit/log.h>
#include <lib/core/context.h>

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

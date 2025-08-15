#include "tools.h"

#include <lib/audit/common_attrs.h>
#include <lib/audit/log.h>
#include <lib/core/context.h>
#include <lib/core/std_tools.h>

using namespace Audit::CommonAttrs;

namespace Crypto {

void auditLogCertInfo(const ContextPtr& ctx, const CertInfoFetcher::Info& info)
{
    if (ctx->skipAuditLog)
        return;
    Audit::addAttrsToContext(ctx,
        {
            AUDIT_ATTR(CERT_SUBJECT_ATTR, info.subject),
        });
}

void addCertInfoAuditAttrs(
    const ContextPtr& ctx, const CertInfoFetcherNNPtr& certInfoFetcher, const QString& certIdOrNameOrAlias)
{
    if (ctx->skipAuditLog)
        return;
    auto info = certInfoFetcher->get(ctx, certIdOrNameOrAlias);
    auditLogCertInfo(ctx, info);
    Audit::addAttrsToContext(ctx,
        {
            AUDIT_ATTR(CERT_NAME_ALIAS_ID_ATTR, certIdOrNameOrAlias),
        });
}
}

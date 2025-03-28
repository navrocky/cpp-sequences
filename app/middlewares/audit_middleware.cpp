// clazy:excludeall=non-pod-global-static
#include "audit_middleware.h"

#include <lib/3rdparty/http-server/httpRequest.h>

#include <lib/auth/permissions_service.h>
#include <lib/auth/std_permissions.h>
#include <lib/core/context.h>
#include <lib/core/exception.h>

#include "../http/tools.h"

static const QString SKIP_AUDIT_HEADER = "X-Skip-Audit";

AuditMiddleware::AuditMiddleware(Opts&& opts)
    : opts(std::move(opts))
{
}

HttpPromise AuditMiddleware::process(HttpDataPtr data)
{
    auto ctx = HTTP::getCtx(data);

    QString skipAuditHeaderValue;
    if (!data->request->header(SKIP_AUDIT_HEADER, &skipAuditHeaderValue))
        return HttpPromise::resolve(data);

    bool skipAudit = !skipAuditHeaderValue.isEmpty() ? skipAuditHeaderValue >> toBool() : false;

    if (skipAudit)
        opts.permissionsService->checkPermission(ctx, Auth::StdPermissions::SKIP_AUDIT);

    ctx->skipAuditLog = skipAudit;
    return HttpPromise::resolve(data);
}

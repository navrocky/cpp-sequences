#include "check_protected_middleware.h"

#include <lib/3rdparty/http-server/httpData.h>
#include <lib/core/context.h>
#include <lib/core/exception.h>
#include "../http/tools.h"

HttpPromise CheckProtectedMiddleware::process(HttpDataPtr data)
{
    auto ctx = HTTP::getCtx(data);
    auto protectedRoute = data->state["protectedRoute"].toBool();
    if (protectedRoute && !ctx->userInfo.has_value())
        throw Core::Exception(Core::StdError::Unauthorized, "<df970485> Authorization required");
    return HttpPromise::resolve(data);
}

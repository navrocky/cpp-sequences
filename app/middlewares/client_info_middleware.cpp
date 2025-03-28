#include "client_info_middleware.h"

#include <lib/3rdparty/http-server/httpRequest.h>
#include <lib/audit/common_attrs.h>
#include <lib/audit/log.h>
// #include <lib/core/context.h>
#include "../http/tools.h"

AUDIT_DEFINE_ATTR(REQUEST_ADDRESS, "Сетевой адрес запроса", Audit::AttrType::STRING)
AUDIT_DEFINE_ATTR(REQUEST_USER_AGENT, "Идентификатор клиента", Audit::AttrType::STRING)

HttpPromise ClientInfoMiddleware::process(HttpDataPtr data)
{
    auto request = data->request;

    QString address;
    QString forwardedForHeaderValue;
    if (request->header("X-Forwarded-For", &forwardedForHeaderValue)) {
        auto values = forwardedForHeaderValue.split(",");
        if (!values.isEmpty())
            address = values.first();
    }

    if (address.isEmpty()) {
        address = data->request->address().toString();
    }

    QString userAgent;
    request->header("User-Agent", &userAgent);

    auto ctx = HTTP::getCtx(data);

    Audit::addAttrsToContext(ctx,
        {
            AUDIT_ATTR(REQUEST_ADDRESS_ATTR, address),
            AUDIT_ATTR(REQUEST_USER_AGENT_ATTR, userAgent),
        });

    return HttpPromise::resolve(data);
}

#include "debug_controller.h"

#include <lib/core/exception.h>

DebugController::DebugController(const HTTP::RequestHandlerPtr& requestHandler, QObject* parent)
    : ApiController(requestHandler, parent)
{
    addRoute(Method::Get, "^/debug/long_request$", { .heavy = true }, this, &DebugController::longRequest);
    addRoute(Method::Get, "^/debug/error$", {}, this, &DebugController::errorRequest);
    addRoute(Method::Get, "^/debug/protected$", {}, this, &DebugController::protectedMethodRequest);
}

HttpPromise DebugController::longRequest(HttpDataPtr data)
{
    bool ok;
    auto duration = requireParameter(data, "duration").toInt(&ok);
    if (!ok)
        throw Core::IllegalArgumentException("<93367048> Invalid duration parameter");
    QStringList sl;
    sl << "<p>" << tr("This request was executed in %1 msec").arg(duration) << "</p>";

    data->response->setStatus(HttpStatus::Ok, renderStatusPage(tr("Long request"), sl.join("")), "text/html");
    return HttpPromise::resolve(data).delay(duration);
}

HttpPromise DebugController::errorRequest(HttpDataPtr data)
{
    auto type = requireParameter(data, "type");
    auto message = requireParameter(data, "message");
    throw Core::Exception(type, message);
}

HttpPromise DebugController::protectedMethodRequest(HttpDataPtr data)
{
    data->response->setStatus(
        HttpStatus::Ok, renderStatusPage(tr("Protected content"), tr("Protected content")), "text/html");
    return HttpPromise::resolve(data);
}

#include "debug_controller.h"

#include <lib/core/exception.h>

DebugController::DebugController(const HTTP::RequestHandlerPtr& requestHandler, QObject* parent)
    : ApiController(requestHandler, parent)
{
    addRoute(Method::Get, "^/debug/long_request$", { .heavy = true }, this, &DebugController::longRequest);
    addRoute(Method::Get, "^/debug/error$", {}, this, &DebugController::errorRequest);
    addRoute(
        Method::Get, "^/debug/protected$", { .protectedMethod = true }, this, &DebugController::protectedMethodRequest);
}

HttpPromise DebugController::longRequest(HttpDataPtr data)
{
    auto duration = requireParameter(data, "duration").asInt();
    QStringList sl;
    sl << "<p>" << tr("This request was executed in %1 msec").arg(duration) << "</p>";

    data->response->setStatus(HttpStatus::Ok, renderStatusPage(tr("Long request"), sl.join("")), "text/html");
    return HttpPromise::resolve(data).delay(duration);
}

HttpPromise DebugController::errorRequest(HttpDataPtr data)
{
    auto type = requireParameter(data, "type").asString();
    auto message = requireParameter(data, "message").asString();
    throw Core::Exception(type, message);
}

HttpPromise DebugController::protectedMethodRequest(HttpDataPtr data)
{
    data->response->setStatus(
        HttpStatus::Ok, renderStatusPage(tr("Protected content"), tr("Protected content")), "text/html");
    return HttpPromise::resolve(data);
}

#include "debug_controller.h"

#include <lib/core/exception.h>

DebugController::DebugController(const RequestHandlerPtr& requestHandler, QObject* parent)
    : HttpController(requestHandler, parent)
{
    addRoute(Method::GET, "^/debug/long_request$", this, &DebugController::longRequest);
}

HttpPromise DebugController::longRequest(HttpDataPtr data)
{
    bool ok;
    auto duration = requireParameter(data, "duration").toInt(&ok);
    if (!ok)
        throw Core::Exception("<93367048> Invalid duration parameter");
    QStringList sl;
    sl << "<p>" << tr("This request was executed in %1 msec").arg(duration) << "</p>";

    data->response->setStatus(HttpStatus::Ok, renderStatusPage(tr("Long request"), sl.join("")), "text/html");
    return HttpPromise::resolve(data).delay(duration);
}

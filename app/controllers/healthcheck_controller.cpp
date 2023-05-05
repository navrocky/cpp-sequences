#include "healthcheck_controller.h"

HealthcheckController::HealthcheckController(const RequestHandlerPtr& requestHandler, QObject* parent)
    : HttpController(requestHandler, parent)
{
    addRoute(Method::Get, "^/healthcheck$", false, this, &HealthcheckController::healthcheck);
}

HttpPromise HealthcheckController::healthcheck(HttpDataPtr data)
{
    // TODO: healthcheck implementation
    data->response->setStatus(HttpStatus::Ok, tr("Everything is fine"), "text/plain");
    return HttpPromise::resolve(data);
}

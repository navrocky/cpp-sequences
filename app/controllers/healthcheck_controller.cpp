#include "healthcheck_controller.h"

HealthcheckController::HealthcheckController(const HTTP::RequestHandlerPtr& requestHandler)
    : HTTP::Controller(requestHandler)
{
    addRoute(Method::Get, "/healthcheck", {}, this, &HealthcheckController::healthcheck);
}

HttpPromise HealthcheckController::healthcheck(HttpDataPtr data)
{
    // TODO: healthcheck implementation
    data->response->setStatus(HttpStatus::Ok, tr("Everything is fine"), "text/plain");
    return HttpPromise::resolve(data);
}

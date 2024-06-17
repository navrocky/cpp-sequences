#pragma once

#include <http/controller.h>

class HealthcheckController : public HTTP::Controller {
    Q_OBJECT
public:
    HealthcheckController(const HTTP::RequestHandlerPtr& requestHandler, QObject* parent = nullptr);

private:
    HttpPromise healthcheck(HttpDataPtr data);
};

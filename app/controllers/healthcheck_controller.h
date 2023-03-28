#pragma once

#include <common/http_controller.h>

class HealthcheckController : public HttpController {
    Q_OBJECT

public:
    HealthcheckController(RequestHandler* requestHandler, QObject* parent = nullptr);

private:
    HttpPromise healthcheck(HttpDataPtr data);
};

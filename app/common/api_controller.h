#pragma once

#include "http_controller.h"

class ApiController : public HttpController {
    Q_OBJECT
public:
    ApiController(const RequestHandlerPtr& requestHandler, QObject* parent = nullptr);

protected:
    HttpPromise handleError(HttpDataPtr data, const std::exception& e) override;
};

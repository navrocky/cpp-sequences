#pragma once

#include "controller.h"

namespace HTTP {

class ApiController : public Controller {
    Q_OBJECT
public:
    ApiController(const RequestHandlerPtr& requestHandler, QObject* parent = nullptr);

protected:
    HttpPromise handleError(HttpDataPtr data, const std::exception& e) override;
};

}



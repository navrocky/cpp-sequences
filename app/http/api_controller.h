#pragma once

#include "controller.h"

namespace HTTP {

class ApiController : public Controller {
    Q_OBJECT
public:
    ApiController(const RequestHandlerPtr& requestHandler, const Opts& opts = Opts());

protected:
    HttpPromise handleError(HttpDataPtr data, const std::exception& e) override;
};

}

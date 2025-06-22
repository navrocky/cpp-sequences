#pragma once

#include <http/api_controller.h>
#include <lib/cp_dss/definitions.h>
#include <lib/audit/definitions.h>

namespace CpDss {

class KeysController : public HTTP::ApiController {
public:
    struct Opts {
        KeysServiceNNPtr keysService;
        Audit::LogNNPtr auditLog;
    };

    KeysController(const HTTP::RequestHandlerPtr& requestHandler, Opts&& opts);

private:
    HttpPromise getKeyParams(HttpDataPtr data);
    HttpPromise keyAgree(HttpDataPtr data);

    Opts opts;
};

}

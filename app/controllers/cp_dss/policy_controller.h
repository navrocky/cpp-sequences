#pragma once

#include <http/api_controller.h>
#include <lib/cp_dss/definitions.h>

namespace CpDss {

class PolicyController : public HTTP::ApiController {
public:
    struct Opts {
        CpDss::PolicyServiceNNPtr policyService;
        bool sslEnabled;
    };

    PolicyController(const HTTP::RequestHandlerPtr& requestHandler, Opts&& opts);

private:
    HttpPromise getPolicy(HttpDataPtr data);
    Opts opts;
};

}

#pragma once

#include <http/api_controller.h>
#include <lib/audit/definitions.h>
#include <lib/key_containers/key_containers.h>
#include <lib/telemetry/core/metrics/definitions.h>

namespace ApiV3 {

class KeyContainersController : public HTTP::ApiController {
    Q_OBJECT
public:
    struct Opts {
        KeyContainers::KeyContainersServiceNNPtr keyContainersService;
        Crypto::ProviderNNPtr cryptoProvider;
        Audit::LogNNPtr auditLog;
        Telemetry::Metrics::ProviderNNPtr metricsProvider;
    };

    KeyContainersController(const HTTP::RequestHandlerPtr& requestHandler, Opts&& opts);

private:
    HttpPromise upload(HttpDataPtr data);
    HttpPromise list(HttpDataPtr data);
    HttpPromise getById(HttpDataPtr data);
    HttpPromise update(HttpDataPtr data);
    HttpPromise remove(HttpDataPtr data);

    Opts opts;
    Telemetry::Metrics::CounterPtr<uint64_t> uploadRequests;
};
}

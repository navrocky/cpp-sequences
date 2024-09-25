#pragma once

#include <http/api_controller.h>
#include <lib/key_containers/key_containers.h>
#include <lib/telemetry/core/metrics/definitions.h>

namespace ApiV3 {

class KeyContainersController : public HTTP::ApiController {
    Q_OBJECT
public:
    KeyContainersController(const HTTP::RequestHandlerPtr& requestHandler,
        const KeyContainers::KeyContainersServiceNNPtr& keyContainersService);

private:
    HttpPromise upload(HttpDataPtr data);
    HttpPromise list(HttpDataPtr data);
    HttpPromise remove(HttpDataPtr data);

    KeyContainers::KeyContainersServiceNNPtr keyContainersService;
    Telemetry::Metrics::CounterPtr<uint64_t> uploadRequests;
};
}

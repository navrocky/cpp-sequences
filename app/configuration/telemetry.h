#pragma once

#include <http/definitions.h>
#include <lib/telemetry/core/metrics/definitions.h>

namespace Configuration {

class Telemetry {
public:
    Telemetry();
    ~Telemetry();

    void configureRequestHandler(const HTTP::RequestHandlerPtr& requestHandler);

    ::Telemetry::Metrics::ProviderNNPtr getProvider();

private:
    struct Impl;
    Impl* d;
};

}

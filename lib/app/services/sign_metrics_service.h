#pragma once

#include <cstdint>

#include <lib/core/context.h>
#include <lib/telemetry/core/metrics/definitions.h>

namespace App {
namespace Services {

class SignMetricsService {
public:
    struct Opts {
        Telemetry::Metrics::ProviderNNPtr metricsProvider;
    };
    SignMetricsService(const Opts& opts);

    void recordSignError(const ContextPtr& ctx, const QString& aliasOrNameOrId);

private:
    Telemetry::Metrics::CounterPtr<uint64_t> signErrorsCounter;
};

}
}

#pragma once

#include <cstdint>

#include <lib/core/context.h>
#include <lib/telemetry/core/metrics/definitions.h>

namespace App {
namespace Services {

class SignMetricsService {
public:
    virtual ~SignMetricsService();
    virtual void recordSignError(const ContextPtr& ctx, const QString& aliasOrNameOrId) = 0;
};

class SignMetricsServiceImpl : public SignMetricsService {
public:
    struct Opts {
        Telemetry::Metrics::ProviderNNPtr metricsProvider;
    };
    SignMetricsServiceImpl(const Opts& opts);

    void recordSignError(const ContextPtr& ctx, const QString& aliasOrNameOrId) override;

private:
    Telemetry::Metrics::CounterPtr<uint64_t> signErrorsCounter;
};

}
}

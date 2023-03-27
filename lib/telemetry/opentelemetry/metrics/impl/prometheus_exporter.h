#pragma once

#include <mutex>

#include <opentelemetry/sdk/metrics/metric_reader.h>
#include <prometheus/metric_family.h>

#include "../prometheus_exporter.h"

namespace OpenTelemetry {
namespace Metrics {
namespace Impl {

class PrometheusExporter : public OpenTelemetry::Metrics::PrometheusExporter,
                           public opentelemetry::sdk::metrics::MetricReader {
public:
    PrometheusExporter();

    QString getMetricsAsText() override;

    opentelemetry::sdk::metrics::AggregationTemporality GetAggregationTemporality(
        opentelemetry::sdk::metrics::InstrumentType instrument_type) const noexcept override;

private:
    bool OnForceFlush(std::chrono::microseconds timeout) noexcept override;
    bool OnShutDown(std::chrono::microseconds timeout) noexcept override;
    std::vector<prometheus::MetricFamily> collect();
    mutable std::mutex collectionLock;
};

}
}
}

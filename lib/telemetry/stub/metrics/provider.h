#pragma once

#include "../../core/metrics/provider.h"

namespace Telemetry {
namespace Stub {
namespace Metrics {

class Provider : public Telemetry::Metrics::Provider {
public:
    Telemetry::Metrics::CounterPtr<uint64_t> createUIntCounter(
        const QString& name, const QString& description, const QString& unit) const override;
    Telemetry::Metrics::HistogramPtr<double> createDoubleHistogram(const QString& name, const QString& description,
        const QString& unit, Telemetry::Metrics::BucketAggregationPtr<double> aggregation) const override;
    Telemetry::Metrics::HistogramPtr<uint64_t> createUIntHistogram(const QString& name, const QString& description,
        const QString& unit, Telemetry::Metrics::BucketAggregationPtr<double> aggregation) const override;
    Telemetry::Metrics::GaugePtr<int64_t> createIntGauge(
        const QString& name, const QString& description, const QString& unit) const override;
};
}
}
}

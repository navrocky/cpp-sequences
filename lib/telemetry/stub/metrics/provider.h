#pragma once

#include "../../core/metrics/provider.h"

namespace Telemetry {
namespace Stub {
namespace Metrics {

class Provider : public Telemetry::Metrics::Provider {
protected:
    Telemetry::Metrics::CounterPtr<uint64_t> createUIntCounterImpl(
        const QString& name, const QString& description, const QString& unit) const override;
    Telemetry::Metrics::HistogramPtr<double> createDoubleHistogramImpl(const QString& name, const QString& description,
        const QString& unit, Telemetry::Metrics::BucketAggregationPtr<double> aggregation) const override;
    Telemetry::Metrics::HistogramPtr<uint64_t> createUIntHistogramImpl(const QString& name, const QString& description,
        const QString& unit, Telemetry::Metrics::BucketAggregationPtr<double> aggregation) const override;
    Telemetry::Metrics::GaugePtr<int64_t> createIntGaugeImpl(
        const QString& name, const QString& description, const QString& unit) const override;
};
}
}
}

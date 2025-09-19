#include "provider.h"

#include "impl/counter.h"
#include "impl/gauge.h"
#include "impl/histogram.h"

namespace Telemetry {
namespace Stub {
namespace Metrics {

Telemetry::Metrics::CounterPtr<uint64_t> Provider::createUIntCounterImpl(
    const QString& name, const QString& description, const QString& unit) const
{
    return std::make_shared<Impl::Counter<uint64_t>>(name, description);
}

Telemetry::Metrics::HistogramPtr<double> Provider::createDoubleHistogramImpl(const QString& name,
    const QString& description, const QString& unit, Telemetry::Metrics::BucketAggregationPtr<double> aggregation) const
{
    return std::make_shared<Impl::Histogram<double>>(name, description);
}

Telemetry::Metrics::HistogramPtr<uint64_t> Provider::createUIntHistogramImpl(const QString& name,
    const QString& description, const QString& unit, Telemetry::Metrics::BucketAggregationPtr<double> aggregation) const
{
    return std::make_shared<Impl::Histogram<uint64_t>>(name, description);
}

Telemetry::Metrics::GaugePtr<int64_t> Provider::createIntGaugeImpl(
    const QString& name, const QString& description, const QString& unit) const
{
    return std::make_shared<Impl::Gauge<int64_t>>(name, description);
}

}
}
}

#include "provider.h"

#include <lib/core/std_tools.h>

#include <QDebug>

#include "counter.h"
#include "gauge.h"
#include "histogram.h"

namespace Telemetry {
namespace Metrics {

namespace {
ProviderPtr currentInstance;
}

ProviderPtr Provider::instance() { return currentInstance; }

void Provider::setInstance(const ProviderPtr& v) { currentInstance = v; }

CounterPtr<uint64_t> Provider::createUIntCounter(const QString& name, const QString& description, const QString& unit)
{
    auto c = createUIntCounterImpl(name, description, unit);
    metrics.push_back(c);
    return c;
}

HistogramPtr<double> Provider::createDoubleHistogram(
    const QString& name, const QString& description, const QString& unit, BucketAggregationPtr<double> aggregation)
{
    auto h = createDoubleHistogramImpl(name, description, unit);
    metrics.push_back(h);
    return h;
}

HistogramPtr<uint64_t> Provider::createUIntHistogram(
    const QString& name, const QString& description, const QString& unit, BucketAggregationPtr<double> aggregation)
{
    auto h = createUIntHistogramImpl(name, description, unit, aggregation);
    metrics.push_back(h);
    return h;
}

GaugePtr<int64_t> Provider::createIntGauge(const QString& name, const QString& description, const QString& unit)
{
    auto g = createIntGaugeImpl(name, description, unit);
    metrics.push_back(g);
    return g;
}

std::vector<Provider::MetricInfo> Provider::getMetricsInfo() const
{
    using namespace std;
    vector<Provider::MetricInfo> res;
    for (const auto& m : getAllMetrics()) {
        visit(
            [&](auto&& arg) {
                MetricInfo mi;
                mi.name = arg->getName();
                mi.description = arg->getDescription();
                using T = decay_t<decltype(arg)>;

                static_assert(is_same_v<T, CounterPtr<uint64_t>> || is_same_v<T, HistogramPtr<double>>
                        || is_same_v<T, HistogramPtr<uint64_t>> || is_same_v<T, GaugePtr<int64_t>>,
                    "<00bf3df2>");

                if constexpr (is_same_v<T, CounterPtr<uint64_t>>)
                    mi.type = "counter<uint64>";
                else if constexpr (is_same_v<T, HistogramPtr<double>>)
                    mi.type = "histogram<double>";
                else if constexpr (is_same_v<T, HistogramPtr<uint64_t>>)
                    mi.type = "histogram<uint64>";
                else if constexpr (is_same_v<T, GaugePtr<int64_t>>)
                    mi.type = "gauge<int64>";

                res.push_back(mi);
            },
            m);
    }
    return res;
}

Provider::Metrics Provider::getAllMetrics() const
{
    std::vector<Metric> res;
    for (const WeakMetric& wm : metrics) {
        std::visit(
            [&](auto&& arg) {
                auto p = arg.lock();
                if (p)
                    res.push_back(p);
            },
            wm);
    }
    return res;
}
}
}

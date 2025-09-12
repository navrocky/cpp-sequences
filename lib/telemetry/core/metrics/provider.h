#pragma once

#include <variant>

#include <QObject>

#include "definitions.h"

namespace Telemetry {
namespace Metrics {

class Provider {
public:
    using Metric = std::variant<CounterPtr<uint64_t>, HistogramPtr<double>, HistogramPtr<uint64_t>, GaugePtr<int64_t>>;
    using Metrics = std::vector<Metric>;

    virtual ~Provider() { }
    static ProviderPtr instance();
    static void setInstance(const ProviderPtr&);

    CounterPtr<uint64_t> createUIntCounter(
        const QString& name, const QString& description = "", const QString& unit = "");

    HistogramPtr<double> createDoubleHistogram(const QString& name, const QString& description = "",
        const QString& unit = "", BucketAggregationPtr<double> aggregation = nullptr);

    HistogramPtr<uint64_t> createUIntHistogram(const QString& name, const QString& description = "",
        const QString& unit = "", BucketAggregationPtr<double> aggregation = nullptr);

    GaugePtr<int64_t> createIntGauge(const QString& name, const QString& description = "", const QString& unit = "");

    Metrics getAllMetrics() const;

    struct MetricInfo {
        QString type;
        QString name;
        QString description;
    };

    std::vector<MetricInfo> getMetricsInfo() const;

protected:
    virtual CounterPtr<uint64_t> createUIntCounterImpl(
        const QString& name, const QString& description = "", const QString& unit = "") const
        = 0;

    virtual HistogramPtr<double> createDoubleHistogramImpl(const QString& name, const QString& description = "",
        const QString& unit = "", BucketAggregationPtr<double> aggregation = nullptr) const
        = 0;

    virtual HistogramPtr<uint64_t> createUIntHistogramImpl(const QString& name, const QString& description = "",
        const QString& unit = "", BucketAggregationPtr<double> aggregation = nullptr) const
        = 0;

    virtual GaugePtr<int64_t> createIntGaugeImpl(
        const QString& name, const QString& description = "", const QString& unit = "") const
        = 0;

private:
    using WeakMetric = std::variant<CounterWeakPtr<uint64_t>, HistogramWeakPtr<double>, HistogramWeakPtr<uint64_t>,
        GaugeWeakPtr<int64_t>>;
    using WeakMetrics = std::vector<WeakMetric>;
    WeakMetrics metrics;
};

}
}

#pragma once

#include <QObject>

#include "../../core/metrics/provider.h"
#include "definitions.h"

namespace OpenTelemetry {
namespace Metrics {

class Provider : public Telemetry::Metrics::Provider {
    Q_DISABLE_COPY(Provider)
public:
    Provider(const QString& appName, const QString& version);
    ~Provider();

    PrometheusExporterPtr getPrometheusExporter() const;

    Telemetry::Metrics::CounterPtr<uint64_t> createUIntCounter(
        const QString& name, const QString& description, const QString& unit) const override;

    Telemetry::Metrics::HistogramPtr<double> createDoubleHistogram(const QString& name, const QString& description,
        const QString& unit, Telemetry::Metrics::BucketAggregationPtr<double> aggregation) const override;

    Telemetry::Metrics::HistogramPtr<uint64_t> createUIntHistogram(const QString& name, const QString& description,
        const QString& unit, Telemetry::Metrics::BucketAggregationPtr<double> aggregation) const override;

    Telemetry::Metrics::GaugePtr<int64_t> createIntGauge(
        const QString& name, const QString& description, const QString& unit) const override;

private:
    void configureAggregation(const QString& name, Telemetry::Metrics::BucketAggregationPtr<double> aggregation) const;

    struct Impl;
    std::shared_ptr<Impl> d;
};
}
}

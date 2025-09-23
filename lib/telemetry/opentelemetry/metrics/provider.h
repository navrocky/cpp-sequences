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

protected:
    Telemetry::Metrics::CounterPtr<uint64_t> createUIntCounterImpl(
        const QString& name, const QString& description, const QString& unit) const override;

    Telemetry::Metrics::HistogramPtr<double> createDoubleHistogramImpl(const QString& name, const QString& description,
        const QString& unit, Telemetry::Metrics::BucketAggregationPtr<double> aggregation) const override;

    Telemetry::Metrics::HistogramPtr<uint64_t> createUIntHistogramImpl(const QString& name, const QString& description,
        const QString& unit, Telemetry::Metrics::BucketAggregationPtr<double> aggregation) const override;

    Telemetry::Metrics::GaugePtr<int64_t> createIntGaugeImpl(
        const QString& name, const QString& description, const QString& unit) const override;

private:
    void configureAggregation(const QString& name, Telemetry::Metrics::BucketAggregationPtr<double> aggregation) const;

    struct Impl;
    std::shared_ptr<Impl> d;
};
}
}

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

    PrometheusExporterPtr getProtheusExporter() const;

    Telemetry::Metrics::CounterPtr createCounter(
        const QString& name, const QString& description, const QString& unit) const override;

    Telemetry::Metrics::HistogramPtr<double> createDoubleHistogram(
        const QString& name, const QString& description = "", const QString& unit = "") const override;

private:
    struct Impl;
    Impl* d;
};

}
}

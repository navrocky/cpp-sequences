#include "provider.h"

#include <opentelemetry/exporters/prometheus/exporter.h>
#include <opentelemetry/sdk/metrics/meter_provider.h>
#include <opentelemetry/sdk/metrics/metric_reader.h>

#include <lib/core/exception.h>

#include "impl/counter.h"
#include "impl/histogram.h"
#include "impl/prometheus_exporter.h"

namespace MetricsApi = opentelemetry::metrics;
namespace MetricsSdk = opentelemetry::sdk::metrics;
namespace MetricsExporter = opentelemetry::exporter::metrics;

namespace OpenTelemetry {
namespace Metrics {

struct Provider::Impl {
    QString appName;
    QString version;
    std::shared_ptr<MetricsApi::MeterProvider> provider;
    PrometheusExporterPtr prometheusExporter;

    opentelemetry::nostd::shared_ptr<opentelemetry::metrics::Meter> getMeter() const
    {
        return provider->GetMeter(appName.toStdString(), version.toStdString());
    }
};

Provider::Provider(const QString& appName, const QString& version)
    : d(new Impl)
{
    d->appName = appName;
    d->version = version;

    auto p = std::make_shared<MetricsSdk::MeterProvider>();
    auto exporter = std::make_shared<OpenTelemetry::Metrics::Impl::PrometheusExporter>();
    p->AddMetricReader(exporter);
    d->prometheusExporter = exporter;

    d->provider = p;
    MetricsApi::Provider::SetMeterProvider(d->provider);
}

Provider::~Provider()
{
    MetricsApi::Provider::SetMeterProvider(std::shared_ptr<MetricsApi::MeterProvider>());
    delete d;
}

PrometheusExporterPtr Provider::getProtheusExporter() const { return d->prometheusExporter; }

Telemetry::Metrics::CounterPtr Provider::createCounter(
    const QString& name, const QString& description, const QString& unit) const
{
    auto meter = d->getMeter();

    return std::make_shared<OpenTelemetry::Metrics::Impl::Counter>(
        meter->CreateUInt64Counter(name.toStdString(), description.toStdString(), unit.toStdString()));
}

Telemetry::Metrics::HistogramPtr<double> Provider::createDoubleHistogram(
    const QString& name, const QString& description, const QString& unit) const
{
    return std::make_shared<OpenTelemetry::Metrics::Impl::Histogram<double>>(
        d->getMeter()->CreateDoubleHistogram(name.toStdString(), description.toStdString(), unit.toStdString()));
}

}
}

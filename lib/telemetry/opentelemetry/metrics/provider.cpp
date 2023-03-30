#include "provider.h"

#include <opentelemetry/exporters/prometheus/exporter.h>
#include <opentelemetry/sdk/metrics/meter_provider.h>
#include <opentelemetry/sdk/metrics/metric_reader.h>

#include <lib/core/exception.h>

#include "../../core/metrics/bucket_aggregation.h"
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
    std::static_pointer_cast<MetricsSdk::MeterProvider>(d->provider)->Shutdown();
    MetricsApi::Provider::SetMeterProvider(std::shared_ptr<MetricsApi::MeterProvider>());
    delete d;
}

PrometheusExporterPtr Provider::getProtheusExporter() const { return d->prometheusExporter; }

Telemetry::Metrics::CounterPtr<uint64_t> Provider::createUIntCounter(
    const QString& name, const QString& description, const QString& unit) const
{
    auto meter = d->getMeter();

    return std::make_shared<OpenTelemetry::Metrics::Impl::Counter<uint64_t>>(
        meter->CreateUInt64Counter(name.toStdString(), description.toStdString(), unit.toStdString()));
}

Telemetry::Metrics::HistogramPtr<double> Provider::createDoubleHistogram(const QString& name,
    const QString& description, const QString& unit, Telemetry::Metrics::BucketAggregationPtr<double> aggregation) const
{
    if (aggregation) {
        configureAggregation(name, aggregation);
    }

    return std::make_shared<OpenTelemetry::Metrics::Impl::Histogram<double>>(
        d->getMeter()->CreateDoubleHistogram(name.toStdString(), description.toStdString(), unit.toStdString()));
}

void Provider::configureAggregation(
    const QString& name, Telemetry::Metrics::BucketAggregationPtr<double> aggregation) const
{
    namespace sdk = opentelemetry::sdk::metrics;
    auto provider = std::static_pointer_cast<sdk::MeterProvider>(d->provider);

    auto config = std::make_shared<sdk::HistogramAggregationConfig>();

    auto explicitBucketAggregation
        = std::dynamic_pointer_cast<Telemetry::Metrics::ExplicitBucketAggregation<double>>(aggregation);
    if (explicitBucketAggregation) {
        config->boundaries_ = explicitBucketAggregation->getBoundaries();
        provider->AddView(
            std::make_unique<sdk::InstrumentSelector>(sdk::InstrumentType::kHistogram, name.toStdString()),
            std::make_unique<sdk::MeterSelector>(d->appName.toStdString(), d->version.toStdString(), ""),
            std::make_unique<sdk::View>("custom_boundaries", "", sdk::AggregationType::kHistogram, config));
    } else {
        throw Core::Exception("<50c4113b> Unsupported type of aggregation");
    }
}

}
}

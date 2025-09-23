#include "telemetry.h"

#include <QCoreApplication>

#include <lib/core/exception.h>

#ifdef USE_OPENTELEMETRY
#include <lib/telemetry/opentelemetry/metrics/prometheus_exporter.h>
#include <lib/telemetry/opentelemetry/metrics/provider.h>
#else
#include <lib/telemetry/stub/metrics/provider.h>
#endif

#include <http/request_handler.h>

namespace Configuration {

struct Telemetry::Impl {
    ::Telemetry::Metrics::ProviderPtr metricsProvider;
#ifdef USE_OPENTELEMETRY
    OpenTelemetry::Metrics::PrometheusExporterPtr prometheusExporter;
#endif
};

Telemetry::Telemetry()
    : d(new Impl)
{
#ifdef USE_OPENTELEMETRY
    auto provider = std::make_shared<OpenTelemetry::Metrics::Provider>(
        QCoreApplication::applicationName(), QCoreApplication::applicationVersion());
    d->metricsProvider = provider;
    d->prometheusExporter = provider->getPrometheusExporter();
#else
    auto provider = std::make_shared<::Telemetry::Stub::Metrics::Provider>();
    d->metricsProvider = provider;
#endif
}

Telemetry::~Telemetry() { delete d; }

void Telemetry::configureRequestHandler(const HTTP::RequestHandlerPtr& requestHandler)
{
#ifdef USE_OPENTELEMETRY
    auto prometheusExporter = d->prometheusExporter;
    requestHandler->addRoute("GET", "/metrics", {}, [prometheusExporter](HttpDataPtr data) {
        auto metrics = prometheusExporter->getMetricsAsText();
        data->response->setStatus(HttpStatus::Ok, metrics, "text/plain");
        return HttpPromise::resolve(data);
    });
#endif
}

::Telemetry::Metrics::ProviderNNPtr Telemetry::getProvider() { return cpp::assume_not_null(d->metricsProvider); }
}

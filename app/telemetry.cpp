#include "telemetry.h"

#include <lib/core/exception.h>

#ifdef USE_OPENTELEMETRY
#include <lib/telemetry/opentelemetry/metrics/prometheus_exporter.h>
#include <lib/telemetry/opentelemetry/metrics/provider.h>
#else
#include <lib/telemetry/stub/metrics/provider.h>
#endif

struct TelemetryConfiguration::Impl {
#ifdef USE_OPENTELEMETRY
    OpenTelemetry::Metrics::PrometheusExporterPtr prometheusExporter;
#endif
};

TelemetryConfiguration::TelemetryConfiguration()
    : d(new Impl)
{
#ifdef USE_OPENTELEMETRY
    auto provider = std::make_shared<OpenTelemetry::Metrics::Provider>(
        QCoreApplication::applicationName(), QCoreApplication::applicationVersion());
    d->prometheusExporter = provider->getProtheusExporter();
    Telemetry::Metrics::Provider::setInstance(provider);
#else
    auto provider = std::make_shared<Telemetry::Stub::Metrics::Provider>();
    Telemetry::Metrics::Provider::setInstance(provider);
#endif
}

TelemetryConfiguration::~TelemetryConfiguration()
{
#ifdef USE_OPENTELEMETRY
    Telemetry::Metrics::Provider::setInstance(nullptr);
#endif
    delete d;
}

void TelemetryConfiguration::configureRequestHandler(BaseRequestHandler& requestHandler)
{
#ifdef USE_OPENTELEMETRY
    auto prometheusExporter = d->prometheusExporter;
    requestHandler.router.addRoute("GET", "^/metrics$", [prometheusExporter](HttpDataPtr data) {
        auto metrics = prometheusExporter->getMetricsAsText();
        data->response->setStatus(HttpStatus::Ok, metrics, "text/plain");
        return HttpPromise::resolve(data);
    });
#endif
}

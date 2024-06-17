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
    d->prometheusExporter = provider->getPrometheusExporter();
    ::Telemetry::Metrics::Provider::setInstance(provider);
#else
    auto provider = std::make_shared<::Telemetry::Stub::Metrics::Provider>();
    ::Telemetry::Metrics::Provider::setInstance(provider);
#endif
}

Telemetry::~Telemetry()
{
#ifdef USE_OPENTELEMETRY
    ::Telemetry::Metrics::Provider::setInstance(nullptr);
#endif
    delete d;
}

void Telemetry::configureRequestHandler(const HTTP::RequestHandlerPtr& requestHandler)
{
#ifdef USE_OPENTELEMETRY
    auto prometheusExporter = d->prometheusExporter;
    requestHandler->addRoute("GET", "^/metrics$", false, [prometheusExporter](HttpDataPtr data) {
        auto metrics = prometheusExporter->getMetricsAsText();
        data->response->setStatus(HttpStatus::Ok, metrics, "text/plain");
        return HttpPromise::resolve(data);
    });
#endif
}

}

#include "request_handler.h"

#include <QElapsedTimer>
#include <QLoggingCategory>
#include <QTimer>
#include <QtConcurrent>

#include <lib/core/exception.h>
#include <lib/telemetry/core/metrics/bucket_aggregation.h>
#include <lib/telemetry/core/metrics/counter.h>
#include <lib/telemetry/core/metrics/histogram.h>
#include <lib/telemetry/core/metrics/provider.h>

#include <common/http_controller.h>

namespace {
Q_LOGGING_CATEGORY(logger, "RequestHandler");
}

namespace Metrics = Telemetry::Metrics;

RequestHandler::RequestHandler()
    : totalRequests(Metrics::Provider::instance()->createUIntCounter(
        "http_server_requests_total", tr("Total requests count"), tr("Unit")))
    , requestDurations(Metrics::Provider::instance()->createDoubleHistogram("http_server_request_duration_seconds",
          tr("Histogram of request latencies"), tr("Seconds"),
          std::make_shared<Metrics::ExplicitBucketAggregation<double>>(
              std::vector<double> { 0.005, 0.01, 0.025, 0.05, 0.1, 0.25, 0.5, 1, 2.5, 5, 10 })))
    , requestsInFlight(0)
{
    if (logger().isDebugEnabled()) {
        QTimer::singleShot(0, this, &RequestHandler::logRoutes);
    }
}

void RequestHandler::addRoute(
    const QString& method, const QString& pathRx, std::function<HttpPromise(HttpDataPtr)> handler)
{
    router.addRoute(method, pathRx, handler);
    routes.push_back(Route { method, pathRx });
}

HttpPromise RequestHandler::handle(HttpDataPtr data)
{
    auto timer = std::make_shared<QElapsedTimer>();
    timer->start();

    auto current = ++requestsInFlight;
    emit requestsInFlightChanged(current);

    return handleImpl(data).then([this, timer](std::shared_ptr<HttpData> data) {
        totalRequests->inc({
            { "code", (int)data->response->status() },
            { "method", data->request->method() },
            { "path", data->request->uriStr() },
        });

        requestDurations->record((double)timer->nsecsElapsed() / 1000'000'000.0,
            {
                { "method", data->request->method() },
                { "path", data->request->uriStr() },
            });

        auto current = --requestsInFlight;
        emit requestsInFlightChanged(current);

        return data;
    });
}

HttpPromise RequestHandler::handleImpl(HttpDataPtr data)
{
    bool foundRoute;
    HttpPromise promise = router.route(data, &foundRoute);
    if (foundRoute)
        return promise;
    return handleNotFound(data);
}

HttpPromise RequestHandler::handleNotFound(HttpDataPtr data)
{
    QStringList sl;
    sl << "<p>" << tr("Specified URL not found:") << "</p>";
    sl << "<p>" << data->request->uri().toString() << "</p>";
    data->response->setStatus(
        HttpStatus::NotFound, HttpController::renderStatusPage(tr("Not found"), sl.join("")), "text/html");
    return HttpPromise::resolve(data);
}

void RequestHandler::logRoutes()
{
    QStringList sl;
    sl << "<28ed121b> Active HTTP routes:";
    int i = 1;
    for (const auto& r : routes) {
        sl << QString("  %1) %2 %3").arg(i++).arg(r.method, r.pathRx);
    }
    qCDebug(logger).noquote() << sl.join("\n");
}

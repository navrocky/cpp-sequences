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

#include "controller.h"
#include "middleware.h"
#include "tools.h"

namespace HTTP {

namespace {
Q_LOGGING_CATEGORY(log, "RequestHandler");

HttpPromise handleMiddlewares(int index, const std::vector<MiddlewarePtr>& middlewares, const HttpDataPtr& data)
{
    if (index < middlewares.size()) {
        auto middleware = middlewares[index];
        return middleware->process(data).then(
            [index, &middlewares](const HttpDataPtr& data) { return handleMiddlewares(index + 1, middlewares, data); });
    }
    return HttpPromise::resolve(data);
}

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
    if (log().isDebugEnabled()) {
        QTimer::singleShot(0, this, &RequestHandler::logRoutes);
    }
}

void RequestHandler::addRoute(const QString& method, const QString& pathRx, bool protectedRoute,
    const std::function<HttpPromise(HttpDataPtr)>& handler,
    const std::function<HttpPromise(HttpDataPtr, const std::exception&)>& errorHandler)
{
    router.addRoute(method, pathRx, [handler, protectedRoute, this, errorHandler](HttpDataPtr data) {
        try {
            if (protectedRoute) {
                data->state["protectedRoute"] = true;
            }

            auto ctx = std::make_shared<Context>();
            ctx->requestId = data->requestId;
            HTTP::setCtx(data, ctx);

            auto result = handleMiddlewares(0, middlewares, data).then([handler](const HttpDataPtr& data) {
                return handler(data);
            });

            if (errorHandler)
                result = result.fail([data, errorHandler](const std::exception& e) { return errorHandler(data, e); });
            return result;
        } catch (const std::exception& e) {
            if (errorHandler)
                return errorHandler(data, e);
            else
                throw;
        }
    });
    routes.push_back(Route { method, pathRx });
}

void RequestHandler::addMiddleware(const MiddlewarePtr& middleware) { middlewares.push_back(middleware); }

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

QStringList headersToList(
    const std::unordered_map<QString, QString, QStringCaseInsensitiveHash, QStringCaseInSensitiveEqual>& headers)
{
    QStringList sl;
    for (const auto& kv : headers) {
        sl << QString("%1: %2").arg(kv.first, kv.second);
    }
    return sl;
}

QString limitStr(const QString& s, int limit = 2000)
{
    if (s.length() <= limit)
        return s;
    return QString("%1 ... (%2 of %3)").arg(s.left(limit)).arg(limit).arg(s.length());
}

HttpPromise RequestHandler::handleImpl(HttpDataPtr data)
{
    if (log().isDebugEnabled()) {
        qCDebug(log).noquote().nospace() << data->requestId << " <d65f5188> Request: \n"
                                         << headersToList(data->request->getHeaders()).join("\n") << "\n\n"
                                         << limitStr(data->request->body());
    }

    bool foundRoute;
    HttpPromise promise = router.route(data, &foundRoute);
    if (!foundRoute)
        promise = handleNotFound(data);

    //    if (log().isDebugEnabled()) {
    //        return promise.then([](HttpDataPtr data) {
    //            qCDebug(log).noquote().nospace() << data->requestId << " <fdbfb225> Response: \n"
    //                                             << headersToList(data->response->getHeaders()).join("\n") << "\n\n"
    //                                             << limitStr(data->response->body());
    //            return data;
    //        });
    //    } else
    return promise;
}

HttpPromise RequestHandler::handleNotFound(HttpDataPtr data)
{
    QStringList sl;
    sl << "<p>" << tr("Specified URL not found:") << "</p>";
    sl << "<blockquote>" << data->request->uri().toString() << "</blockquote>";
    data->response->setStatus(
        HttpStatus::NotFound, Controller::renderStatusPage(tr("Not found"), sl.join("")), "text/html");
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
    qCDebug(log).noquote() << sl.join("\n");
}

}

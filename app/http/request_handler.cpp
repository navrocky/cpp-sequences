#include "request_handler.h"

#include <QElapsedTimer>
#include <QLoggingCategory>
#include <QTimer>
#include <QtConcurrent>

#include <lib/core/exception.h>
#include <lib/core/http_tools.h>
#include <lib/core/logger.h>
#include <lib/telemetry/core/metrics/bucket_aggregation.h>
#include <lib/telemetry/core/metrics/counter.h>
#include <lib/telemetry/core/metrics/gauge.h>
#include <lib/telemetry/core/metrics/histogram.h>
#include <lib/telemetry/core/metrics/provider.h>

#include "controller.h"
#include "middleware.h"
#include "tools.h"

namespace HTTP {

namespace {
Q_LOGGING_CATEGORY(log, "HTTP::RequestHandler");

HttpPromise handleMiddlewares(size_t index, const std::vector<MiddlewareNNPtr>& middlewares, const HttpDataPtr& data)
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

RequestHandler::RequestHandler(const Opts& opts)
    : opts(opts)
    , totalRequestsCounter(Metrics::Provider::instance()->createUIntCounter(
          "http_server_requests_total", tr("Total requests count"), tr("Unit")))
    , failedRequestsCounter(Metrics::Provider::instance()->createUIntCounter(
          "http_server_requests_failed", tr("Failed requests count"), tr("Unit")))
    , requestDurationsHistogram(Metrics::Provider::instance()->createDoubleHistogram(
          "http_server_request_duration_seconds", tr("Histogram of request latencies"), tr("Seconds"),
          std::make_shared<Metrics::ExplicitBucketAggregation<double>>(
              std::vector<double> { 0.005, 0.01, 0.025, 0.05, 0.1, 0.25, 0.5, 1, 2.5, 5, 10 })))
    , heavyRequestsInFlightGauge(Metrics::Provider::instance()->createIntGauge(
          "http_server_heavy_requests_in_flight", tr("Current number of heavy requests in incoming que"), tr("Number")))
    , tooManyRequestsCounter(Metrics::Provider::instance()->createUIntCounter("http_server_too_many_requests",
          tr("Current number declined requests with \"TOO_MANY_REQUESTS\" error"), tr("Unit")))
    , requestsInFlight(0)
    , heavyRequestsInFlight(0)
    , currentRequestId(0)
{
    if (log().isDebugEnabled()) {
        QTimer::singleShot(0, this, &RequestHandler::logRoutes);
    }

    Core::logInit(log, "<d5c7d7d1>",
        {
            LOG_VAR(opts.maxRequestsInFlight),
            LOG_VAR(opts.basePath),
        });
}

void RequestHandler::addRoute(const QString& method, const QString& path, const RouteOpts& routeOpts,
    const std::function<HttpPromise(HttpDataPtr)>& handler,
    const std::function<HttpPromise(HttpDataPtr, const std::exception&)>& errorHandler)
{
    auto fullPath = Core::joinPath(opts.basePath, path);
    if (fullPath.isEmpty())
        fullPath = "/";

    router.addRoute(
        method, Core::convertRouteToRx(fullPath), [handler, routeOpts, this, errorHandler](HttpDataPtr data) {
            try {
                if (routeOpts.protectedMethod) {
                    data->state["protectedRoute"] = true;
                }

                auto ctx = std::make_shared<Context>();
                ctx->requestId = Core::RequestId(data->requestId);
                HTTP::setCtx(data, ctx);

                if (routeOpts.heavy) {
                    if (heavyRequestsInFlight >= opts.maxRequestsInFlight) {
                        qCWarning(log).noquote()
                            << ctx->requestId << "<fbe491e0> Request rejected "
                            << QString("%1 %2").arg(data->request->method(), data->request->uriStr())
                            << ". Too many requests. Current limit is" << opts.maxRequestsInFlight;
                        tooManyRequestsCounter->inc({
                            { "method", data->request->method() },
                            { "path", data->request->uriStr() },
                        });
                        data->response->setStatus(HttpStatus::TooManyRequests,
                            renderErrorJson("TOO_MANY_REQUESTS",
                                QString("The limit of incoming requests has been reached. Current limit is %1")
                                    .arg(opts.maxRequestsInFlight),
                                QStringList(), "0a51b7e9"));
                        return HttpPromise::resolve(data);
                    }
                    ++heavyRequestsInFlight;
                    updateHeavyRequestsHistogram();
                }

                auto result = handleMiddlewares(0, middlewares, data)
                                  .then([handler](const HttpDataPtr& data) { return handler(data); })
                                  .then([this, routeOpts](HttpDataPtr data) {
                                      if (routeOpts.heavy) {
                                          --heavyRequestsInFlight;
                                          updateHeavyRequestsHistogram();
                                      }
                                      return HttpPromise::resolve(data);
                                  });

                if (errorHandler)
                    result = result.fail([data, errorHandler, routeOpts, this](const std::exception& e) {
                        if (routeOpts.heavy) {
                            --heavyRequestsInFlight;
                            updateHeavyRequestsHistogram();
                        }
                        return errorHandler(data, e);
                    });
                return result;
            } catch (const std::exception& e) {
                if (routeOpts.heavy) {
                    --heavyRequestsInFlight;
                    updateHeavyRequestsHistogram();
                }
                if (errorHandler)
                    return errorHandler(data, e);
                else
                    throw;
            }
        });
    routes.push_back(Route { method, fullPath });
}

void RequestHandler::addMiddleware(const MiddlewareNNPtr& middleware) { middlewares.push_back(middleware); }

QJsonDocument RequestHandler::renderErrorJson(
    const QString& code, const QString& message, const QStringList& causedBy, const QString& uid)
{
    QJsonObject o;
    if (!code.isEmpty())
        o["code"] = code;
    o["error"] = message;
    if (!causedBy.empty()) {
        QJsonArray causedByArr;
        for (const auto& s : causedBy) {
            causedByArr.push_back(s);
        }
        o["causedBy"] = causedByArr;
    }
    if (!uid.isEmpty())
        o["uid"] = uid;
    return QJsonDocument(o);
}

QString RequestHandler::getBasePath() const { return opts.basePath; }

HttpPromise RequestHandler::handle(HttpDataPtr data)
{
    auto timer = std::make_shared<QElapsedTimer>();
    timer->start();

    auto requestId = ++currentRequestId;
    if (opts.watchDog)
        opts.watchDog->startRequest(requestId);

    auto current = ++requestsInFlight;
    emit requestsInFlightChanged(current);

    totalRequestsCounter->inc({
        { "method", data->request->method() },
        { "path", data->request->uriStr() },
    });

    return handleImpl(data)
        .then([this, timer, requestId](std::shared_ptr<HttpData> data) {
            int status = int(data->response->status());
            if (status < 200 || status > 299) {
                failedRequestsCounter->inc({
                    { "status", (int)data->response->status() },
                    { "method", data->request->method() },
                    { "path", data->request->uriStr() },
                });
            }

            requestDurationsHistogram->record((double)timer->nsecsElapsed() / 1000'000'000.0,
                {
                    { "method", data->request->method() },
                    { "path", data->request->uriStr() },
                });

            auto current = --requestsInFlight;
            emit requestsInFlightChanged(current);

            if (opts.watchDog)
                opts.watchDog->stopRequest(requestId);

            return data;
        })
        .fail([requestId, this, data](const std::exception& err) {
            failedRequestsCounter->inc({
                { "status", 0 },
                { "method", data->request->method() },
                { "path", data->request->uriStr() },
            });

            auto current = --requestsInFlight;
            emit requestsInFlightChanged(current);
            if (opts.watchDog)
                opts.watchDog->stopRequest(requestId);
            return HttpPromise::reject(err);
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
    if (opts.logRequests && log().isDebugEnabled()) {
        qCDebug(log).noquote().nospace() << Core::RequestId(data->requestId) << " <d65f5188> Request: \n"
                                         << headersToList(data->request->getHeaders()).join("\n") << "\n\n"
                                         << limitStr(data->request->body(), opts.logRequestsMaxSize);
    }

    bool foundRoute;
    HttpPromise promise = router.route(data, &foundRoute);
    if (!foundRoute)
        promise = handleNotFound(data);

    if (opts.logResponses && log().isDebugEnabled()) {
        auto maxSize = opts.logResponsesMaxSize;
        return promise.then([maxSize](HttpDataPtr data) {
            qCDebug(log).noquote().nospace() << Core::RequestId(data->requestId) << " <fdbfb225> Response: \n"
                                             << "Status: " << (int)data->response->status() << "\n"
                                             << headersToList(data->response->getHeaders()).join("\n") << "\n\n"
                                             << limitStr(data->response->body(), maxSize);
            return data;
        });
    } else
        return promise;
}

HttpPromise RequestHandler::handleNotFound(HttpDataPtr data)
{
    QString acceptedEncoding;
    data->request->header("Accept", &acceptedEncoding);

    if (acceptedEncoding.split(",").contains("application/json")) {
        data->response->setStatus(HttpStatus::NotFound,
            RequestHandler::renderErrorJson("NOT_FOUND",
                QString("Specified URL not found: %1").arg(data->request->uri().toString()), QStringList(),
                "761f29e2"));
    } else {
        auto basePath = HTTP::getBasePath(data, opts.basePath);
        QStringList sl;
        sl << "<p>" << tr("Specified URL not found:") << "</p>";
        sl << "<blockquote>" << data->request->uri().toString() << "</blockquote>";
        data->response->setStatus(
            HttpStatus::NotFound, Controller::renderStatusPage(tr("Not found"), sl.join(""), basePath), "text/html");
    }

    return HttpPromise::resolve(data);
}

void RequestHandler::logRoutes()
{
    auto sortedRoutes = routes;
    std::sort(sortedRoutes.begin(), sortedRoutes.end());

    QStringList sl;
    sl << "<28ed121b> Active HTTP routes:";
    int i = 1;
    for (const auto& r : sortedRoutes) {
        sl << QString("  %1) %2 %3").arg(i++).arg(r.method, r.path);
    }
    qCDebug(log).noquote() << sl.join("\n");
}

void RequestHandler::updateHeavyRequestsHistogram() { heavyRequestsInFlightGauge->record(heavyRequestsInFlight); }

bool RequestHandler::Route::operator<(const Route& r2) { return path < r2.path; }

}

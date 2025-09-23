#pragma once

#include <functional>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#include <lib/3rdparty/http-server/httpRequestHandler.h>
#include <lib/3rdparty/http-server/httpRequestRouter.h>
#pragma GCC diagnostic pop

#include <lib/core/definitions.h>
#include <lib/telemetry/core/metrics/definitions.h>

#include "definitions.h"

namespace HTTP {

class RequestHandler : public HttpRequestHandler {
    Q_OBJECT
public:
    struct Opts {
        QString basePath;
        int maxRequestsInFlight = 100;
        bool logRequests = true;
        int logRequestsMaxSize = 2000;
        bool logResponses = false;
        int logResponsesMaxSize = 2000;
        Core::RequestsWatchDogNNPtr watchDog;
        Telemetry::Metrics::ProviderNNPtr metricsProvider;
    };

    RequestHandler(const Opts& opts);

    struct RouteOpts {
        bool protectedMethod = false;
        bool heavy = false; // тяжелые запросы подсчитываются и на них действует лимит maxRequestsInFlight
    };

    void addRoute(const QString& method, const QString& path, const RouteOpts& routeOpts,
        const std::function<HttpPromise(HttpDataPtr)>& handler,
        const std::function<HttpPromise(HttpDataPtr, const std::exception&)>& errorHandler = nullptr);

    void addMiddleware(const MiddlewareNNPtr& middleware);

    static QJsonDocument renderErrorJson(
        const QString& code, const QString& message, const QStringList& causedBy, const QString& uid);

    QString getBasePath() const;

signals:
    void requestsInFlightChanged(int);

private:
    struct Route {
        QString method;
        QString path;
        bool operator<(const Route& r2);
    };

    HttpPromise handle(HttpDataPtr data) override;
    HttpPromise handleImpl(HttpDataPtr data);
    HttpPromise handleNotFound(HttpDataPtr data);
    void logRoutes();
    void updateHeavyRequestsHistogram();

    Opts opts;
    Telemetry::Metrics::CounterPtr<uint64_t> totalRequestsCounter;
    Telemetry::Metrics::CounterPtr<uint64_t> failedRequestsCounter;
    Telemetry::Metrics::HistogramPtr<double> requestDurationsHistogram;
    Telemetry::Metrics::GaugePtr<int64_t> heavyRequestsInFlightGauge;
    Telemetry::Metrics::CounterPtr<uint64_t> tooManyRequestsCounter;
    HttpRequestRouter router;

    std::vector<Route> routes;
    std::atomic_int requestsInFlight;
    std::vector<MiddlewareNNPtr> middlewares;
    std::atomic_int heavyRequestsInFlight;
};

QString addTrailingSlashToPathRx(const QString& pathRx);

}

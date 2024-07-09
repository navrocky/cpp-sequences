#pragma once

#include <functional>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#include <lib/3rdparty/http-server/httpRequestHandler.h>
#include <lib/3rdparty/http-server/httpRequestRouter.h>
#pragma GCC diagnostic pop

#include <lib/telemetry/core/metrics/definitions.h>

class RequestHandler : public HttpRequestHandler {
    Q_OBJECT
public:
    RequestHandler(const QString& username, const QString& password);

    void addRoute(const QString& method, const QString& pathRx, bool protectedMethod,
        const std::function<HttpPromise(HttpDataPtr)>& handler,
        const std::function<HttpPromise(HttpDataPtr, const std::exception&)>& errorHandler = nullptr);

signals:
    void requestsInFlightChanged(int);

private:
    HttpPromise handle(HttpDataPtr data) override;
    HttpPromise handleImpl(HttpDataPtr data);
    HttpPromise handleNotFound(HttpDataPtr data);
    void checkBasicAuth(HttpDataPtr data);
    void logRoutes();

    Telemetry::Metrics::CounterPtr<uint64_t> totalRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> failedRequests;
    Telemetry::Metrics::HistogramPtr<double> requestDurations;
    HttpRequestRouter router;

    struct Route {
        QString method;
        QString pathRx;
    };
    std::vector<Route> routes;
    std::atomic_int requestsInFlight;
    QString username;
    QString password;
};

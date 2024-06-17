#pragma once

#include <functional>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#include <lib/3rdparty/http-server/httpRequestHandler.h>
#include <lib/3rdparty/http-server/httpRequestRouter.h>
#pragma GCC diagnostic pop

#include <lib/telemetry/core/metrics/definitions.h>

#include "definitions.h"

namespace HTTP {

class RequestHandler : public HttpRequestHandler {
    Q_OBJECT
public:
    RequestHandler();

    void addRoute(const QString& method, const QString& pathRx, bool protectedRoute,
        const std::function<HttpPromise(HttpDataPtr)>& handler,
        const std::function<HttpPromise(HttpDataPtr, const std::exception&)>& errorHandler = nullptr);

    void addMiddleware(const MiddlewarePtr& middleware);

signals:
    void requestsInFlightChanged(int);

private:
    HttpPromise handle(HttpDataPtr data) override;
    HttpPromise handleImpl(HttpDataPtr data);
    HttpPromise handleNotFound(HttpDataPtr data);
    void logRoutes();

    Telemetry::Metrics::CounterPtr<uint64_t> totalRequests;
    Telemetry::Metrics::HistogramPtr<double> requestDurations;
    HttpRequestRouter router;

    struct Route {
        QString method;
        QString pathRx;
    };
    std::vector<Route> routes;
    std::atomic_int requestsInFlight;
    std::vector<MiddlewarePtr> middlewares;
};

}

#pragma once

#include <functional>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#include <lib/3rdparty/http-server/httpRequestHandler.h>
#include <lib/3rdparty/http-server/httpRequestRouter.h>
#pragma GCC diagnostic pop

#include <lib/telemetry/core/metrics/definitions.h>

class BaseRequestHandler : public HttpRequestHandler {
    Q_OBJECT
public:
    BaseRequestHandler();

    HttpPromise handle(HttpDataPtr data) override;

    HttpRequestRouter router;

    QString requireParameter(const HttpDataPtr& data, const QString& parameterName);
    HttpPromise handleAsync(HttpDataPtr data, const std::function<HttpDataPtr()>& block);

protected:
    QString renderStatusPage(const QString& header, const QString& body);

private:
    HttpPromise handleHealthcheck(HttpDataPtr data);
    HttpPromise handleNotFound(HttpDataPtr data);
    HttpPromise handleMainPage(HttpDataPtr data);

    Telemetry::Metrics::CounterPtr totalRequests;
};

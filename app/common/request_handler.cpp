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
Q_LOGGING_CATEGORY(log, "RequestHandler");
}

namespace Metrics = Telemetry::Metrics;

RequestHandler::RequestHandler(const QString& username, const QString& password)
    : totalRequests(Metrics::Provider::instance()->createUIntCounter(
          "http_server_requests_total", tr("Total requests count"), tr("Unit")))
    , failedRequests(Metrics::Provider::instance()->createUIntCounter(
          "http_server_requests_failed", tr("Failed requests count"), tr("Unit")))
    , requestDurations(Metrics::Provider::instance()->createDoubleHistogram("http_server_request_duration_seconds",
          tr("Histogram of request latencies"), tr("Seconds"),
          std::make_shared<Metrics::ExplicitBucketAggregation<double>>(
              std::vector<double> { 0.005, 0.01, 0.025, 0.05, 0.1, 0.25, 0.5, 1, 2.5, 5, 10 })))
    , requestsInFlight(0)
    , username(username.trimmed())
    , password(password.trimmed())
{
    if (log().isDebugEnabled()) {
        QTimer::singleShot(0, this, &RequestHandler::logRoutes);
    }
}

void RequestHandler::addRoute(const QString& method, const QString& pathRx, bool protectedMethod,
    const std::function<HttpPromise(HttpDataPtr)>& handler,
    const std::function<HttpPromise(HttpDataPtr, const std::exception&)>& errorHandler)
{
    router.addRoute(method, pathRx, [handler, protectedMethod, this, errorHandler](HttpDataPtr data) {
        try {
            if (protectedMethod)
                checkBasicAuth(data);
            auto result = handler(data);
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

HttpPromise RequestHandler::handle(HttpDataPtr data)
{
    auto timer = std::make_shared<QElapsedTimer>();
    timer->start();

    auto current = ++requestsInFlight;
    emit requestsInFlightChanged(current);

    totalRequests->inc({
        { "method", data->request->method() },
        { "path", data->request->uriStr() },
    });

    return handleImpl(data).then([this, timer](std::shared_ptr<HttpData> data) {
        int status = int(data->response->status());
        if (status < 200 || status > 299) {
            failedRequests->inc({
                { "status", (int)data->response->status() },
                { "method", data->request->method() },
                { "path", data->request->uriStr() },
            });
        }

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
        HttpStatus::NotFound, HttpController::renderStatusPage(tr("Not found"), sl.join("")), "text/html");
    return HttpPromise::resolve(data);
}

static const QRegularExpression basicAuthRx("^Basic (.+)$", QRegularExpression::PatternOption::CaseInsensitiveOption);

void RequestHandler::checkBasicAuth(HttpDataPtr data)
{
    QString auth;
    if (!data->request->header("Authorization", &auth))
        throw Core::Exception(Core::StdError::Unauthorized, "<df970485> Authorization required");
    auto m = basicAuthRx.match(auth);
    if (!m.hasMatch())
        throw Core::Exception(Core::StdError::Forbidden, "<9299202e> Basic authorization required");

    auto pair = QString::fromUtf8(QByteArray::fromBase64(m.captured(1).toUtf8())).split(":");
    if (pair.size() != 2)
        throw Core::Exception(Core::StdError::IllegalArgument, "<52b712c4> Invalid basic auth value");
    auto reqUsername = pair[0].trimmed();
    auto reqPassword = pair[1].trimmed();
    if (reqUsername != username || reqPassword != password)
        throw Core::Exception(Core::StdError::Forbidden, "<9792e5da> Wrong username or password");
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

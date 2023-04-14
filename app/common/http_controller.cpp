#include "http_controller.h"

#include <QLoggingCategory>
#include <QtConcurrent>

#include <lib/core/exception.h>

#include "request_handler.h"

namespace {
Q_LOGGING_CATEGORY(log, "HttpController")
}

HttpController::HttpController(const RequestHandlerPtr& requestHandler, QObject* parent)
    : QObject(parent)
    , requestHandler(requestHandler)
{
}

QString HttpController::requireParameter(const HttpDataPtr& data, const QString& parameterName)
{
    auto algorithmName = data->request->parameter(parameterName);
    if (algorithmName.isEmpty())
        throw Core::Exception(
            Core::StdError::ArgumentRequired, QObject::tr("<4939e784> \"%1\" parameter required").arg(parameterName));
    return algorithmName;
}

HttpPromise HttpController::handleAsync(HttpDataPtr data, const std::function<HttpDataPtr()>& block)
{
    return QtPromise::resolve(QtConcurrent::run([data, block]() {
        try {
            return block();
        } catch (const Core::Exception& e) {
            throw;
        } catch (const std::exception& e) {
            throw Core::InternalErrorException(e.what());
        }
    }));
}

QString HttpController::renderStatusPage(const QString& title, const QString& body)
{
    QStringList sl;
    sl << "<!DOCTYPE html>"
       << "<html lang=\"" << QLocale().bcp47Name() << "\">"
       << "<head>"
       << "<meta charset=\"utf-8\">"
       << "<title>" << title << "</title>"
       << "</head>"
       << "<body>"
       << "<h1>" << title << "</h1>" << body << "<hr>"
       << "Signer " << QCoreApplication::applicationVersion() << "</body>"
       << "</html>";
    return sl.join("");
}

QString HttpController::getRequestHost(const HttpRequest& request)
{
    QString proto;
    QString host;

    QString forwarded;
    if (request.header("Forwarded", &forwarded)) {
        auto pairs = forwarded.split(";");
        for (const auto& p : pairs) {
            auto kv = p.split("=");
            if (kv.size() != 2)
                throw Core::IllegalArgumentException("<9bfe1ead>");
            auto k = kv[0].trimmed();
            auto v = kv[1].trimmed();
            if (k == "host")
                host = v;
            else if (k == "proto")
                proto = v;
        }
    }

    if (proto.isEmpty())
        request.header("X-Forwarded-Proto", &proto);
    if (proto.isEmpty())
        proto = "http";

    if (host.isEmpty())
        request.header("X-Forwarded-Host", &host);
    if (host.isEmpty())
        request.header("Host", &host);
    if (host.isEmpty())
        throw Core::InternalErrorException("<1b59db16> Cannot detect host");

    return QString("%1://%2").arg(proto, host);
}

void HttpController::addRoute(Method method, QString pathRx, std::function<HttpPromise(HttpDataPtr)> handler)
{
    QString m;
    switch (method) {
        case Method::Get:
            m = "GET";
            break;
        case Method::Post:
            m = "POST";
            break;
    }
    requestHandler->addRoute(m, pathRx, [handler, this](HttpDataPtr data) {
        try {
            return handler(data).fail([data, this](const std::exception& e) { return handleError(data, e); });
        } catch (const std::exception& e) {
            return handleError(data, e);
        }
    });
}

HttpPromise HttpController::handleError(HttpDataPtr data, const std::exception& e)
{
    qCCritical(log).noquote() << data->requestId << e.what();

    QStringList sl;
    sl << "<p>" << e.what() << "</p>";
    data->response->setStatus(HttpStatus::InternalServerError, renderStatusPage(tr("Error"), sl.join("")), "text/html");
    return HttpPromise::resolve(data);
}

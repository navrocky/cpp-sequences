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

HttpPromise HttpController::handleAsync(const std::function<HttpDataPtr()>& block)
{
    return QtPromise::resolve(QtConcurrent::run([block]() {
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
       << "<link rel=\"stylesheet\" href=\"/css/pico.min.css\">"
       << "</head>"
       << "<body>"
       << "<main class=\"container\">"
       << "<h1><img src=\"/swagger/signer-logo.svg\" style=\"margin-right:20px\">" << title << "</h1>" << body << "<hr>"
       << "<small>Version " << QCoreApplication::applicationVersion() << "</small></main>"
       << "</body>"
       << "</html>";
    return sl.join("");
}

QString HttpController::getRequestHost(const HttpRequest& request)
{
    QString proto;
    QString host;

    QString forwarded;
    if (request.header("Forwarded", &forwarded)) {
        const auto pairs = forwarded.split(";");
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

void HttpController::addRoute(Method method, QString pathRx, const RequestHandler::RouteOpts& routeOpts,
    std::function<HttpPromise(HttpDataPtr)> handler)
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
    requestHandler->addRoute(m, pathRx, routeOpts, handler,
        std::bind(&HttpController::handleError, this, std::placeholders::_1, std::placeholders::_2));
}

HttpPromise HttpController::handleError(HttpDataPtr data, const std::exception& e)
{
    qCCritical(log).noquote() << data->requestId << e.what();

    auto coreException = dynamic_cast<const Core::Exception*>(&e);

    QString code = Core::StdError::InternalError;
    if (coreException)
        code = coreException->getType();

    QStringList sl;
    sl << "<p>" << e.what() << "</p>";
    data->response->setStatus(codeToStatus(code), renderStatusPage(tr("Error"), sl.join("")), "text/html");
    return HttpPromise::resolve(data);
}

HttpStatus HttpController::codeToStatus(const QString& code)
{
    if (code == Core::StdError::InternalError)
        return HttpStatus::InternalServerError;
    if (code == Core::StdError::NotFound)
        return HttpStatus::NotFound;
    if (code == Core::StdError::IllegalArgument || code == Core::StdError::ArgumentRequired)
        return HttpStatus::BadRequest;
    if (code == Core::StdError::NotImplemented)
        return HttpStatus::NotImplemented;
    if (code == Core::StdError::Unauthorized)
        return HttpStatus::Unauthorized;
    if (code == Core::StdError::Forbidden)
        return HttpStatus::Forbidden;
    return HttpStatus::InternalServerError;
}

#include "controller.h"

#include <QLoggingCategory>
#include <QtConcurrent>

#include <lib/3rdparty/http-server/httpRequest.h>
#include <lib/core/exception.h>
#include <lib/core/http_tools.h>

#include "request_handler.h"
#include "tools.h"

namespace HTTP {

namespace {
Q_LOGGING_CATEGORY(log, "HTTP::Controller")
}

Controller::Controller(const RequestHandlerPtr& requestHandler, const Opts& opts)
    : requestHandler(requestHandler)
    , opts(opts)
{
}

HttpPromise Controller::handleAsync(const std::function<HttpDataPtr()>& block)
{
    return QtPromise::resolve(QtConcurrent::run([block]() {
        try {
            return block();
        } catch (const Core::Exception& e) {
            throw;
        } catch (const std::exception& e) {
            const char* what = e.what();
            // TODO: Здесь в дальнейшем надо будет сохранить стектрейс оригинального исключения
            throw Core::InternalErrorException(what);
        }
    }));
}

QString Controller::renderStatusPage(const QString& title, const QString& body, const QString& basePath)
{
    QStringList sl;
    sl << "<!DOCTYPE html>"
       << "<html lang=\"" << QLocale().bcp47Name() << "\">"
       << "<head>"
       << "<meta charset=\"utf-8\">"
       << "<title>" << title << "</title>"
       << QString("<link rel=\"stylesheet\" href=\"%1\">").arg(Core::joinPath(basePath, "/css/pico.min.css"))
       << "</head>"
       << "<body>"
       << "<main class=\"container\">"
       << QString("<h1><img src=\"%1\" style=\"margin-right:20px\">")
              .arg(Core::joinPath(basePath, "/swagger/signer-logo.svg"))
       << title << "</h1>" << body << "<hr>"
       << "<small>Version " << QCoreApplication::applicationVersion() << "</small></main>"
       << "</body>"
       << "</html>";
    return sl.join("");
}

QString getRequestHost(const HttpRequest& request, bool sslEnabled)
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
        proto = sslEnabled ? "https" : "http";

    if (host.isEmpty())
        request.header("X-Forwarded-Host", &host);
    if (host.isEmpty())
        request.header("Host", &host);
    if (host.isEmpty())
        throw Core::InternalErrorException("<1b59db16> Cannot detect host");

    return QString("%1://%2").arg(proto, host);
}

RequiredParameter Controller::requireParameter(const HttpDataPtr& data, const QString& name)
{
    return RequiredParameter(data, name);
}

OptionalParameter Controller::optParameter(const HttpDataPtr& data, const QString& name)
{
    return OptionalParameter(data, name);
}

void Controller::addRoute(Method method, QString path, const RequestHandler::RouteOpts& routeOpts,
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
        case Method::Put:
            m = "PUT";
            break;
        case Method::Patch:
            m = "PATCH";
            break;
        case Method::Delete:
            m = "DELETE";
            break;
    }

    auto finalPath = Core::joinPath(opts.basePath, path);
    requestHandler->addRoute(m, finalPath, routeOpts, handler,
        std::bind(&Controller::handleError, this, std::placeholders::_1, std::placeholders::_2));
}

HttpPromise Controller::handleError(HttpDataPtr data, const std::exception& e)
{
    qCCritical(log).noquote() << Core::RequestId(data->requestId) << Core::exceptionToString(e);

    auto coreException = dynamic_cast<const Core::Exception*>(&e);

    QString code = Core::StdError::InternalError;
    if (coreException)
        code = coreException->getType();

    QString acceptedEncoding;
    data->request->header("Accept", &acceptedEncoding);

    QStringList causedBy;
    Core::iterateInnerExceptions(e, [&](const auto& e, int level) {
        if (level > 0)
            causedBy.push_back(e.what());
    });

    if (acceptedEncoding.split(",").contains("application/json")) {
        QString uid;
        QString message;
        if (coreException) {
            uid = coreException->getUid();
            message = coreException->getMessage();
        } else {
            message = QString::fromUtf8(e.what());
        }

        data->response->setStatus(codeToStatus(code), RequestHandler::renderErrorJson(code, message, causedBy, uid));
    } else {
        QString basePath;
        try {
            basePath = getBasePath(data);
        } catch (...) {
            // ignore errors here
        }
        QStringList sl;
        sl << "<p>" << e.what() << "</p>";
        for (const auto& s : causedBy) {
            sl << "<p>Caused by: " << s << "</p>";
        }
        data->response->setStatus(
            codeToStatus(code), renderStatusPage(tr("Error"), sl.join(""), basePath), "text/html");
    }
    return HttpPromise::resolve(data);
}

HttpStatus Controller::codeToStatus(const QString& code)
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
    if (code == Core::StdError::AlreadyExists)
        return HttpStatus::Conflict;
    if (code == Core::StdError::IllegalState)
        return HttpStatus::UnprocessableEntity;
    if (code == Core::StdError::Timeout)
        return HttpStatus::RequestTimeout;
    return HttpStatus::InternalServerError;
}

ContextPtr Controller::getCtx(const HttpDataPtr& data) { return HTTP::getCtx(data); }

QString Controller::getBasePath(HttpDataPtr data) { return HTTP::getBasePath(data, requestHandler->getBasePath()); }

}

#include "base_request_handler.h"

#include <QtConcurrent>

#include <lib/core/exception.h>
#include <lib/telemetry/core/metrics/counter.h>
#include <lib/telemetry/core/metrics/provider.h>

BaseRequestHandler::BaseRequestHandler()
    : totalRequests(Telemetry::Metrics::Provider::instance()->createCounter(
        "total_requests", tr("Total requests count"), tr("Unit")))
{
    router.addRoute("GET", "^/healthcheck$", this, &BaseRequestHandler::handleHealthcheck);
    router.addRoute("GET", "^/$", this, &BaseRequestHandler::handleMainPage);
}

HttpPromise BaseRequestHandler::handleAsync(HttpDataPtr data, const std::function<HttpDataPtr()>& block)
{
    static QRegularExpression re("\\s*<([0-9a-f]+)>\\s*");
    return QtPromise::resolve(QtConcurrent::run([data, block]() {
        try {
            return block();
        } catch (const std::exception& e) {
            auto message = QString::fromUtf8(e.what());
            QString uid;

            auto match = re.match(message);
            if (match.hasMatch()) {
                uid = match.captured(1);
                message.remove(match.capturedStart(0), match.capturedLength(0));
            }

            QJsonObject o;
            o["error"] = message;
            o["error_uid"] = uid;
            data->response->setStatus(HttpStatus::InternalServerError, QJsonDocument(o));
            return data;
        }
    }));
}

HttpPromise BaseRequestHandler::handle(HttpDataPtr data)
{
    totalRequests->inc();

    bool foundRoute;
    HttpPromise promise = router.route(data, &foundRoute);
    if (foundRoute)
        return promise;
    return handleNotFound(data);
}

HttpPromise BaseRequestHandler::handleHealthcheck(HttpDataPtr data)
{
    // TODO: healthcheck implementation
    data->response->setStatus(HttpStatus::Ok, tr("Everything is fine"), "text/plain");
    return HttpPromise::resolve(data);
}

HttpPromise BaseRequestHandler::handleNotFound(HttpDataPtr data)
{
    QStringList sl;
    sl << "<p>" << tr("Specified URL not found:") << "</p>";
    sl << "<p>" << data->request->uri().toString() << "</p>";
    data->response->setStatus(HttpStatus::NotFound, renderStatusPage(tr("Not found"), sl.join("")), "text/html");
    return HttpPromise::resolve(data);
}

HttpPromise BaseRequestHandler::handleMainPage(HttpDataPtr data)
{
    QStringList sl;
    sl << "<p>" << tr("This is a cryptographic service with the following features:") << "</p>"
       << "<ul>"
       << "<li>" << tr("sign binary and text data") << "</li>"
       << "<li>" << tr("verify signature of signed data") << "</li>"
       << "<li>" << tr("calculate digest (hash)") << "</li>"
       << "<li>" << tr("sign XML with XMLDSig algorithm and SMEV specific") << "</li>"
       << "<li>" << tr("getting certificate info") << "</li>"
       << "</ul>";
    data->response->setStatus(HttpStatus::Ok, renderStatusPage(tr("Signer"), sl.join("")), "text/html");
    return HttpPromise::resolve(data);
}

QString BaseRequestHandler::renderStatusPage(const QString& title, const QString& body)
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

QString BaseRequestHandler::requireParameter(const HttpDataPtr& data, const QString& parameterName)
{
    auto algorithmName = data->request->parameter(parameterName);
    if (algorithmName.isEmpty())
        throw Core::Exception(QObject::tr("<4939e784> \"%1\" parameter required").arg(parameterName));
    return algorithmName;
}

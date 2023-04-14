#include "http_controller.h"

#include <QLoggingCategory>
#include <QtConcurrent>

#include <lib/core/exception.h>

#include "request_handler.h"

class HttpControllerException : public QException {
public:
    HttpControllerException(const std::string& msg)
        : msg(msg)
    {
    }
    const char* what() const noexcept override { return msg.c_str(); }
    void raise() const override { throw *this; }
    QException* clone() const override { return new HttpControllerException(msg); }

private:
    std::string msg;
};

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
        throw Core::Exception(QObject::tr("<4939e784> \"%1\" parameter required").arg(parameterName));
    return algorithmName;
}

HttpPromise HttpController::handleAsync(HttpDataPtr data, const std::function<HttpDataPtr()>& block)
{
    return QtPromise::resolve(QtConcurrent::run([data, block]() {
        try {
            return block();
        } catch (const std::exception& e) {
            throw HttpControllerException(e.what());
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

void HttpController::addRoute(Method method, QString pathRx, std::function<HttpPromise(HttpDataPtr)> handler)
{
    QString m;
    switch (method) {
        case Method::GET:
            m = "GET";
            break;
        case Method::POST:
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

#include "http_controller.h"

#include <QLoggingCategory>
#include <QtConcurrent>

#include <lib/core/exception.h>

namespace {
Q_LOGGING_CATEGORY(log, "HttpController")
}

HttpController::HttpController(RequestHandler* requestHandler, QObject* parent)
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
    static QRegularExpression re("\\s*<([0-9a-f]+)>\\s*");
    return QtPromise::resolve(QtConcurrent::run([data, block]() {
        try {
            return block();
        } catch (const std::exception& e) {
            qCCritical(log).noquote() << data->requestId << e.what();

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
    requestHandler->addRoute(m, pathRx, handler);
}

#include "api_controller.h"

#include <QLoggingCategory>

namespace {
Q_LOGGING_CATEGORY(log, "ApiController")
}

ApiController::ApiController(const RequestHandlerPtr& requestHandler, QObject* parent)
    : HttpController(requestHandler, parent)
{
}

HttpPromise ApiController::handleError(HttpDataPtr data, const std::exception& e)
{
    qCCritical(log).noquote() << data->requestId << e.what();

    auto message = QString::fromUtf8(e.what());
    QString uid;

    static QRegularExpression re("\\s*<([0-9a-f]+)>\\s*");
    auto match = re.match(message);
    if (match.hasMatch()) {
        uid = match.captured(1);
        message.remove(match.capturedStart(0), match.capturedLength(0));
    }

    QJsonObject o;
    o["error"] = message;
    o["error_uid"] = uid;
    data->response->setStatus(HttpStatus::InternalServerError, QJsonDocument(o));
    return HttpPromise::resolve(data);
}

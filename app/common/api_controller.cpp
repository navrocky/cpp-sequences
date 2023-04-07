#include "api_controller.h"

#include <QLoggingCategory>

#include <lib/core/exception.h>

namespace {
Q_LOGGING_CATEGORY(log, "ApiController")

HttpStatus codeToStatus(const QString& code)
{
    if (code == Core::StdError::InternalError)
        return HttpStatus::InternalServerError;
    if (code == Core::StdError::ObjectNotFound)
        return HttpStatus::NotFound;
    if (code == Core::StdError::IllegalArgument || code == Core::StdError::ArgumentRequired)
        return HttpStatus::BadRequest;
    if (code == Core::StdError::NotImplemented)
        return HttpStatus::InternalServerError;
    return HttpStatus::InternalServerError;
}

}

ApiController::ApiController(const RequestHandlerPtr& requestHandler, QObject* parent)
    : HttpController(requestHandler, parent)
{
}

HttpPromise ApiController::handleError(HttpDataPtr data, const std::exception& e)
{
    qCCritical(log).noquote() << data->requestId << e.what();

    auto coreException = dynamic_cast<const Core::Exception*>(&e);

    QString code = Core::StdError::InternalError;
    QString uid;
    QString message;

    if (coreException) {
        code = coreException->getType();
        uid = coreException->getUid();
        message = coreException->getMessage();
    } else {
        code = Core::StdError::InternalError;
        message = QString::fromUtf8(e.what());
    }

    QJsonObject o;
    o["code"] = code;
    o["error"] = message;
    o["uid"] = uid;
    data->response->setStatus(codeToStatus(code), QJsonDocument(o));
    return HttpPromise::resolve(data);
}

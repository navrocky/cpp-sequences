#include "api_controller.h"

#include <QLoggingCategory>

#include <lib/core/exception.h>

#include "request_handler.h"

namespace HTTP {

namespace {
Q_LOGGING_CATEGORY(log, "ApiController")
}

ApiController::ApiController(const RequestHandlerPtr& requestHandler, QObject* parent)
    : Controller(requestHandler, parent)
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

    data->response->setStatus(codeToStatus(code), RequestHandler::renderErrorJson(code, message, uid));
    return HttpPromise::resolve(data);
}

}

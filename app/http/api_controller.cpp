#include "api_controller.h"

#include <QLoggingCategory>

#include <lib/core/exception.h>

#include "request_handler.h"

namespace HTTP {

namespace {
Q_LOGGING_CATEGORY(log, "HTTP::ApiController")
}

ApiController::ApiController(const RequestHandlerPtr& requestHandler, const Opts& opts)
    : Controller(requestHandler, opts)
{
}

HttpPromise ApiController::handleError(HttpDataPtr data, const std::exception& e)
{
    qCCritical(log).noquote() << Core::RequestId(data->requestId)
                              << "<6a58c526> Error handled:" << Core::exceptionToString(e);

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

    QStringList causedBy;
    Core::iterateInnerExceptions(e, [&](const auto& e, int level) {
        if (level > 0)
            causedBy.push_back(e.what());
    });

    data->response->setStatus(codeToStatus(code), RequestHandler::renderErrorJson(code, message, causedBy, uid));
    return HttpPromise::resolve(data);
}

}

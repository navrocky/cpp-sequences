#include "api_controller.h"

#include <QLoggingCategory>

#include <lib/core/exception.h>

namespace HTTP {

namespace {
Q_LOGGING_CATEGORY(log, "ApiController")
}

ApiController::ApiController(const RequestHandlerPtr& requestHandler, QObject* parent)
    : Controller(requestHandler, parent)
{
}

QString ApiController::tryGetStrParameter(const HttpDataPtr& data, const QString& name) const
{
    auto v = data->request->formField(name);
    if (!v.isEmpty()) {
        if (v[v.length() - 1] == '\r')
            v = v.chopped(1);
        return v;
    }
    return data->request->parameter(name);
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

QString ApiController::requireStrParameter(const HttpDataPtr& data, const QString& name) const
{
    auto v = data->request->formField(name);
    if (!v.isEmpty()) {
        if (v[v.length() - 1] == '\r')
            v = v.chopped(1);
        if (!v.isEmpty())
            return v;
    }
    return requireParameter(data, name);
}

QByteArray ApiController::requireDataParameter(const HttpDataPtr& data, const QString& name) const
{
    auto f = data->request->formFile(name);
    if (f.file)
        return f.file->readAll();
    auto param = requireStrParameter(data, name);
    return param.toUtf8();
}

}

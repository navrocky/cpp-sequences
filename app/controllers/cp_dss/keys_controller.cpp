#include "keys_controller.h"

#include <http/tools.h>

#include "common.h"

namespace CpDss {

KeysController::KeysController(const HTTP::RequestHandlerPtr& requestHandler, Opts&& opts)
    : ApiController(requestHandler, { .basePath = DSS_API_BASE_PATH })
    , opts(std::move(opts))
{
    addRoute(Method::Get, "keys/{id}/params", { .protectedMethod = true, .heavy = true }, this,
        &KeysController::getKeyParams);
    addRoute(Method::Post, "keys/agree", { .protectedMethod = true, .heavy = true }, this, &KeysController::keyAgree);
}

HttpPromise KeysController::getKeyParams(HttpDataPtr data)
{
    auto ctx = HTTP::getCtx(data);

    auto param = requireParameter(data, "param").asString();

    QString result;

    // TODO
    if (param == "container_extensions")
        result = "null";
    else if (param == "key_permissions")
        result = "null";
    else if (param == "KeySpec")
        result = "\"1\"";
    else
        throw Core::IllegalArgumentException(QString("<813afae7> Unsupported param: %1").arg(param));

    data->response->setStatus(HttpStatus::Ok, result, Core::ContentType::APPLICATION_JSON_UTF8);
    return QtPromise::resolve(data);
}

HttpPromise KeysController::keyAgree(HttpDataPtr data)
{
    // TODO: не понятно что за строка и как она формируется
    data->response->setStatus(HttpStatus::Ok, QByteArray("\"9DqXywypf5DO4loXeseR+X08NjJYWUVIK9y9A2szgyM=\""),
        Core::ContentType::APPLICATION_JSON_UTF8);
    return QtPromise::resolve(data);
}
}

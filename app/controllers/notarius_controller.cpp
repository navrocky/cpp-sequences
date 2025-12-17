#include "notarius_controller.h"

#include <http/tools.h>
#include <lib/notarius/service.h>

void applyBaseInfoResponse(QJsonObject& o, const Notarius::BaseInfoResponse& p)
{
    o["expireAt"] = p.expireAt.toMSecsSinceEpoch();
    o["hash"] = p.hash;
    o["instanceId"] = p.instanceId;
}

QJsonValue operator>>(const Notarius::InfoResponse& p, const ToJsonMarker&)
{
    QJsonObject o;
    o["configuration"] = p.configuration;
    o["createdAt"] = p.createdAt.toMSecsSinceEpoch();
    o["gitCommit"] = p.gitCommit;
    o["group"] = p.group;
    o["name"] = p.name;
    o["version"] = p.version;
    return o;
}

QJsonValue operator>>(const Notarius::ComponentInfoResponse& p, const ToJsonMarker&)
{
    QJsonObject o;
    applyBaseInfoResponse(o, p);
    o["info"] = p.info >> toJson();
    return o;
}

QJsonValue operator>>(const Notarius::HealthCheckResponse& p, const ToJsonMarker&)
{
    QJsonObject o;
    applyBaseInfoResponse(o, p);
    return o;
}

NotariusController::NotariusController(Opts&& opts)
    : HTTP::Controller(opts.requestHandler.as_nullable())
    , opts(std::move(opts))
{
    HTTP::RequestHandler::RouteOpts routeOpts = { .protectedMethod = false, .heavy = true };

    addRoute(Method::Get, "/component-info/info", {}, this, &NotariusController::componentInfo);
    addRoute(Method::Get, "/component-info/health-check", {}, this, &NotariusController::healthCheck);
    addRoute(Method::Post, "/CERTIFICATE", routeOpts, this, &NotariusController::certificate);
    addRoute(Method::Post, "/SIGN", routeOpts, this, &NotariusController::sign);
    addRoute(Method::Post, "/VERIFY", routeOpts, this, &NotariusController::verify);
}

HttpPromise NotariusController::certificate(HttpDataPtr data)
{
    return handleAsync([data, this]() {
        auto ctx = HTTP::getCtx(data);
        ctx->internalCall = true;
        auto response = opts.notariusService->getCertificate(ctx, data->request->body());
        data->response->setStatus(HttpStatus::Ok, response, "application/octet-stream");
        return data;
    });
}

HttpPromise NotariusController::sign(HttpDataPtr data)
{
    return handleAsync([data, this]() {
        auto ctx = HTTP::getCtx(data);
        ctx->internalCall = true;
        auto response = opts.notariusService->sign(ctx, data->request->body());
        data->response->setStatus(HttpStatus::Ok, response, "application/octet-stream");
        return data;
    });
}

HttpPromise NotariusController::verify(HttpDataPtr data)
{
    return handleAsync([data, this]() {
        auto ctx = HTTP::getCtx(data);
        ctx->internalCall = true;
        auto response = opts.notariusService->verify(ctx, data->request->body());
        data->response->setStatus(HttpStatus::Ok, response, "application/octet-stream");
        return data;
    });
}

HttpPromise NotariusController::componentInfo(HttpDataPtr data)
{
    return handleAsync([data, this]() {
        auto ctx = HTTP::getCtx(data);
        auto response = opts.notariusService->getComponentInfo(ctx);
        data->response->setStatus(HttpStatus::Ok, toJsonDocument(response >> toJson()));
        return data;
    });
}

HttpPromise NotariusController::healthCheck(HttpDataPtr data)
{
    return handleAsync([data, this]() {
        auto ctx = HTTP::getCtx(data);
        auto response = opts.notariusService->healthCheck(ctx);
        data->response->setStatus(HttpStatus::Ok, toJsonDocument(response >> toJson()));
        return data;
    });
}

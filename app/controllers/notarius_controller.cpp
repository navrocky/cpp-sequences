#include "notarius_controller.h"

#include <http/tools.h>
#include <lib/notarius/service.h>

NotariusController::NotariusController(Opts&& opts)
    : HTTP::Controller(opts.requestHandler.as_nullable())
    , opts(std::move(opts))
{
    HTTP::RequestHandler::RouteOpts routeOpts = { .protectedMethod = true, .heavy = true };

    addRoute(Method::Post, "/CERTIFICATE", routeOpts, this, &NotariusController::certificate);
    addRoute(Method::Post, "/SIGN", routeOpts, this, &NotariusController::sign);
    addRoute(Method::Post, "/VERIFY", routeOpts, this, &NotariusController::verify);
}

HttpPromise NotariusController::certificate(HttpDataPtr data)
{
    return handleAsync([data, this]() {
        auto ctx = HTTP::getCtx(data);
        auto response = opts.notariusService->getCertificate(ctx, data->request->body());
        data->response->setStatus(HttpStatus::Ok, response, "application/octet-stream");
        return data;
    });
}

HttpPromise NotariusController::sign(HttpDataPtr data)
{
    return handleAsync([data, this]() {
        auto ctx = HTTP::getCtx(data);
        auto response = opts.notariusService->sign(ctx, data->request->body());
        data->response->setStatus(HttpStatus::Ok, response, "application/octet-stream");
        return data;
    });
}

HttpPromise NotariusController::verify(HttpDataPtr data)
{
    return handleAsync([data, this]() {
        auto ctx = HTTP::getCtx(data);
        auto response = opts.notariusService->verify(ctx, data->request->body());
        data->response->setStatus(HttpStatus::Ok, response, "application/octet-stream");
        return data;
    });
}

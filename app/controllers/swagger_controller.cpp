#include "swagger_controller.h"

#include <QCoreApplication>
#include <QJsonDocument>
#include <QRegularExpression>

#include <lib/core/exception.h>
#include <lib/core/http_tools.h>
#include <lib/core/std_tools.h>
#include <lib/core/yaml_tools.h>
#include <lib/openid/configuration.h>
#include <lib/openid/configuration_service.h>
#include <lib/templates/template.h>

#include <http/tools.h>

namespace {

HttpPromise handleWithConf(const ContextPtr& ctx, const OpenId::ConfigurationServicePtr& openIdConfService,
    const std::function<HttpPromise(OpenId::ConfigurationPtr conf)>& block)
{
    if (openIdConfService) {
        return openIdConfService->getConfiguration(ctx)
            .then([block](const OpenId::ConfigurationNNPtr& conf) { return block(conf.as_nullable()); })
            .fail([block] {
                std::throw_with_nested(Core::InternalErrorException("<5acfb7ee> Cannot get OpenID configuration"));
                return block(nullptr);
            });
    } else {
        return block(nullptr);
    }
}

}

SwaggerController::SwaggerController(const HTTP::RequestHandlerPtr& requestHandler, const Opts& opts)
    : BaseStaticController("/static", requestHandler)
    , opts(opts)
{
    addRoute(Method::Get, "/swagger/openapi.json", {}, this, &SwaggerController::handleOpenApi);
    addRoute(Method::Get, "/swagger/swagger-initializer.js", {}, this, &SwaggerController::handleInitializer);
    addStaticRoute(Method::Get, "/swagger/**", false);
}

HttpPromise SwaggerController::handleOpenApi(HttpDataPtr data)
{
    auto basePath = getBasePath(data);
    auto optsCopy = opts;
#ifndef USE_CRYPTOPRO_DSS
    optsCopy.hideApiDss = true;
#endif
    auto ctx = getCtx(data);
    return handleWithConf(
        ctx, opts.openIdConfService, [data, optsCopy, basePath](const OpenId::ConfigurationPtr& conf) {
            auto authEnpoint = conf ? conf->authorizationEndpoint : QString();
            auto tokenEnpoint = conf ? conf->tokenEndpoint : QString();

            auto vars = QVariantMap {
                { "version", QCoreApplication::applicationVersion() },
                { "baseUrl", Core::joinPath(HTTP::getRequestHost(*data->request, optsCopy.sslEnabled), basePath) },
                { "appName", optsCopy.appName },
                { "productInfoUrl", optsCopy.productInfoUrl },
                { "hideApiV1", optsCopy.hideApiV1 },
                { "hideApiV2", optsCopy.hideApiV2 },
                { "hideApiV3", optsCopy.hideApiV3 },
                { "hideApiV2AndV3", optsCopy.hideApiV2 && optsCopy.hideApiV3 },
                { "hideApiDss", optsCopy.hideApiDss },
                { "hideApiNotarius", optsCopy.hideApiNotarius },
                { "hideApiOther", optsCopy.hideApiOther },
#ifdef USE_OPENTELEMETRY
                { "hideMetrics", false },
#else
                { "hideMetrics", true },
#endif
                {
                    "oAuth2",
                    QVariantMap {
                        { "enabled", conf != nullptr },
                        { "authUrl", authEnpoint },
                        { "tokenUrl", tokenEnpoint },
                    },
                },
            };

            auto yamlText = HTTP::readFile(":/static/openapi.yaml");
            auto processedYaml = Templates::renderTemplate(yamlText, vars).toStdString();

            auto yaml = YAML::Load(processedYaml);
            auto v = Core::convertYamlNodeToQVariant(yaml);
            auto json = QJsonDocument::fromVariant(v);
            data->response->setStatus(HttpStatus::Ok, json);

            return HttpPromise::resolve(data);
        });
}

HttpPromise SwaggerController::handleInitializer(HttpDataPtr data)
{
    auto clientId = opts.clientId;
    auto initializerText = HTTP::readFile(":/static/swagger-initializer.js");
    auto result = Templates::renderTemplate(initializerText,
        {
            {
                "oAuth2",
                QVariantMap {
                    { "clientId", clientId },
                },
            },
        });
    data->response->setStatus(HttpStatus::Ok, result, "text/javascript");
    return HttpPromise::resolve(data);
}

#include "swagger_controller.h"

#include <QCoreApplication>
#include <QJsonDocument>
#include <QRegularExpression>

#include <lib/core/exception.h>
#include <lib/core/std_tools.h>
#include <lib/core/yaml_tools.h>
#include <lib/openid/configuration.h>
#include <lib/openid/configuration_service.h>
#include <lib/templates/template.h>

namespace {

HttpPromise handleWithConf(const OpenId::ConfigurationServicePtr& openIdConfService,
    const std::function<HttpPromise(OpenId::ConfigurationPtr conf)>& block)
{
    if (openIdConfService) {
        return openIdConfService->getConfiguration().then(
            [block](const OpenId::ConfigurationNNPtr& conf) { return block(conf.as_nullable()); });
    } else {
        return block(nullptr);
    }
}

QString readFile(const QString& name)
{
    QFile f(name);
    if (!f.open(QFile::ReadOnly))
        throw Core::InternalErrorException(QString("<6e95c5ce> Cannot open file: %1").arg(name));
    return QString::fromUtf8(f.readAll());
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
    auto sslEnabled = opts.sslEnabled;
    return handleWithConf(opts.openIdConfService, [data, sslEnabled](const OpenId::ConfigurationPtr& conf) {
        auto authEnpoint = conf ? conf->authorizationEndpoint : QString();
        auto tokenEnpoint = conf ? conf->tokenEndpoint : QString();

        auto vars = QVariantMap {
            { "version", QCoreApplication::applicationVersion() },
            { "baseUrl", HTTP::getRequestHost(*data->request, sslEnabled) },
            {
                "oAuth2",
                QVariantMap {
                    { "enabled", conf != nullptr },
                    { "authUrl", authEnpoint },
                    { "tokenUrl", tokenEnpoint },
                },
            },
        };

        auto yamlText = readFile(":/static/openapi.yaml");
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
    return handleWithConf(opts.openIdConfService, [data, clientId](const OpenId::ConfigurationPtr& conf) {
        auto initializerText = readFile(":/static/swagger-initializer.js");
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
    });
}

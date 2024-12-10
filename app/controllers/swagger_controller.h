#pragma once

#include <http/base_static_controller.h>
#include <lib/openid/definitions.h>

class SwaggerController : public HTTP::BaseStaticController {
public:
    struct Opts {
        bool sslEnabled;
        QString clientId;
        OpenId::ConfigurationServicePtr openIdConfService;
        QString appName;
        QString productInfoUrl;
        bool hideApiV1;
        bool hideApiV2;
        bool hideApiV3;
        bool hideApiDss;
        bool hideApiOther;
    };

    SwaggerController(const HTTP::RequestHandlerPtr& requestHandler, const Opts& opts);

private:
    HttpPromise handleOpenApi(HttpDataPtr data);
    HttpPromise handleInitializer(HttpDataPtr data);

    Opts opts;
};

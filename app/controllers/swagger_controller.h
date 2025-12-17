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
        bool hideApiV1 = false;
        bool hideApiV2 = false;
        bool hideApiV3 = false;
        bool hideApiDss = false;
        bool hideApiNotarius = false;
        bool hideApiOther = false;
    };

    SwaggerController(const HTTP::RequestHandlerPtr& requestHandler, const Opts& opts);

private:
    HttpPromise handleOpenApi(HttpDataPtr data);
    HttpPromise handleInitializer(HttpDataPtr data);

    Opts opts;
};

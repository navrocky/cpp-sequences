#pragma once

#include <http/base_static_controller.h>

class SwaggerController : public HTTP::BaseStaticController {
public:
    SwaggerController(const HTTP::RequestHandlerPtr& requestHandler, bool sslEnabled);

private:
    QMap<QString, QString> createVars(const QString& baseUrl);

    HttpPromise handleOpenApi(HttpDataPtr data);
    bool sslEnabled;
};

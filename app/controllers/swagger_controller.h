#pragma once

#include <common/base_static_controller.h>

class SwaggerController : public BaseStaticController {
public:
    SwaggerController(const RequestHandlerPtr& requestHandler);

private:
    QMap<QString, QString> createVars(const QString& baseUrl);

    HttpPromise handleOpenApi(HttpDataPtr data);
};

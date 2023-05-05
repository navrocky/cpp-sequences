#pragma once

#include <common/static_controller.h>

class SwaggerController : public StaticController {
public:
    SwaggerController(const RequestHandlerPtr& requestHandler);

private:
    QMap<QString, QString> createVars(const QString& baseUrl);

    HttpPromise handleOpenApi(HttpDataPtr data);
};

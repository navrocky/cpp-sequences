#pragma once

#include "http_controller.h"

class StaticController : public HttpController {
    Q_OBJECT
public:
    StaticController(const QString& resourcesPath, const RequestHandlerPtr& requestHandler);

    HttpPromise handleStatic(HttpDataPtr data);

private:
    QString resourcesPath;
};

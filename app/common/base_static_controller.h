#pragma once

#include "http_controller.h"

class BaseStaticController : public HttpController {
    Q_OBJECT
public:
    BaseStaticController(const QString& resourcesPath, const RequestHandlerPtr& requestHandler);

protected:
    void addStaticRoute(Method method, QString pathRx, bool protectedMethod);

private:
    HttpPromise handleStatic(HttpDataPtr data);

    QString resourcesPath;
};

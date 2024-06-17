#pragma once

#include "controller.h"

namespace HTTP {

class BaseStaticController : public Controller {
    Q_OBJECT
public:
    BaseStaticController(const QString& resourcesPath, const RequestHandlerPtr& requestHandler);

protected:
    void addStaticRoute(Method method, QString pathRx, bool protectedMethod);

private:
    HttpPromise handleStatic(HttpDataPtr data);

    QString resourcesPath;
};

}

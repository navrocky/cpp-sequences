#pragma once

#include <common/http_controller.h>

class DebugController : public HttpController {
    Q_OBJECT
public:
    DebugController(const RequestHandlerPtr& requestHandler, QObject* parent = nullptr);

private:
    HttpPromise longRequest(HttpDataPtr data);
};

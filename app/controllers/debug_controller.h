#pragma once

#include <common/http_controller.h>

class DebugController : public HttpController {
    Q_OBJECT
public:
    DebugController(RequestHandler* requestHandler, QObject* parent = nullptr);

private:
    HttpPromise longRequest(HttpDataPtr data);
};

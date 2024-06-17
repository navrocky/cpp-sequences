#pragma once

#include <http/api_controller.h>

class DebugController : public HTTP::ApiController {
    Q_OBJECT
public:
    DebugController(const HTTP::RequestHandlerPtr& requestHandler, QObject* parent = nullptr);

private:
    HttpPromise longRequest(HttpDataPtr data);
    HttpPromise errorRequest(HttpDataPtr data);
    HttpPromise protectedMethodRequest(HttpDataPtr data);
};

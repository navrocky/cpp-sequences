#pragma once

#include <common/api_controller.h>

class DebugController : public ApiController {
    Q_OBJECT
public:
    DebugController(const RequestHandlerPtr& requestHandler, QObject* parent = nullptr);

private:
    HttpPromise longRequest(HttpDataPtr data);
    HttpPromise errorRequest(HttpDataPtr data);
    HttpPromise protectedMethodRequest(HttpDataPtr data);
};

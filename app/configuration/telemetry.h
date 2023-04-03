#pragma once

#include <common/request_handler.h>

namespace Configuration {

class Telemetry {
public:
    Telemetry();
    ~Telemetry();

    void configureRequestHandler(RequestHandler& requestHandler);
private:
    struct Impl;
    Impl* d;
};

}

#pragma once

#include <common/definitions.h>

namespace Configuration {

class Telemetry {
public:
    Telemetry();
    ~Telemetry();

    void configureRequestHandler(const RequestHandlerPtr& requestHandler);

private:
    struct Impl;
    Impl* d;
};

}

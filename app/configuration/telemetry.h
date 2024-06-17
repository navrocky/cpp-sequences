#pragma once

#include <http/definitions.h>

namespace Configuration {

class Telemetry {
public:
    Telemetry();
    ~Telemetry();

    void configureRequestHandler(const HTTP::RequestHandlerPtr& requestHandler);

private:
    struct Impl;
    Impl* d;
};

}

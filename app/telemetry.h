#pragma once

#include <common/request_handler.h>

class TelemetryConfiguration {
public:
    TelemetryConfiguration();
    ~TelemetryConfiguration();

    void configureRequestHandler(RequestHandler& requestHandler);
private:
    struct Impl;
    Impl* d;
};

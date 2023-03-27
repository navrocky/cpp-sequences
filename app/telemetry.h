#pragma once

#include "base_request_handler.h"

class TelemetryConfiguration {
public:
    TelemetryConfiguration();
    ~TelemetryConfiguration();

    void configureRequestHandler(BaseRequestHandler& requestHandler);
private:
    struct Impl;
    Impl* d;
};

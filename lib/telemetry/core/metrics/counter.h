#pragma once

namespace Telemetry {
namespace Metrics {

class Counter {
public:
    virtual void add(int d) = 0;
    void inc();
};

}
}

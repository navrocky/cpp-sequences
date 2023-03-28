#pragma once

#include "attrs.h"

namespace Telemetry {
namespace Metrics {

class Counter {
public:
    virtual void add(int d, const Attrs& attrs = Attrs()) = 0;
    void inc(const Attrs& attrs = Attrs());
};

}
}

#pragma once

#include "attrs.h"

namespace Telemetry {
namespace Metrics {

template <typename T>
class Gauge {
public:
    virtual ~Gauge() { }
    virtual void record(T value, const Attrs& attrs = Attrs()) = 0;
};

}
}

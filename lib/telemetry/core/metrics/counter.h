#pragma once

#include "attrs.h"

namespace Telemetry {
namespace Metrics {

template <typename T>
class Counter {
public:
    virtual ~Counter() { }
    virtual void add(T d, const Attrs& attrs = Attrs()) = 0;
    void inc(const Attrs& attrs = Attrs()) { add(1, attrs); }
};

}
}

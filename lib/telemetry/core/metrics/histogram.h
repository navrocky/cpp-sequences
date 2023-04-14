#pragma once

#include "attrs.h"

namespace Telemetry {
namespace Metrics {

template <typename T>
class Histogram {
public:
    virtual void record(const T& value, const Attrs& attrs = Attrs()) = 0;
};

}
}

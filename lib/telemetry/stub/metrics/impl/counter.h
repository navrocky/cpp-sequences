#pragma once

#include "../../../core/metrics/counter.h"

namespace Telemetry {
namespace Stub {
namespace Metrics {
namespace Impl {

template <typename T>
class Counter : public Telemetry::Metrics::Counter<T> {
public:
    void add(T d, const Telemetry::Metrics::Attrs& attrs) override { }
};

}
}
}
}

#pragma once

#include "../../../core/metrics/gauge.h"

namespace Telemetry {
namespace Stub {
namespace Metrics {
namespace Impl {

template <typename T>
class Gauge : public Telemetry::Metrics::Gauge<T> {
public:
    void record(T value, const Telemetry::Metrics::Attrs& attrs = Telemetry::Metrics::Attrs()) override {};
};

}
}
}
}

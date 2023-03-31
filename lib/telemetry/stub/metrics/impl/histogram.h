#pragma once

#include "../../../core/metrics/histogram.h"

namespace Telemetry {
namespace Stub {
namespace Metrics {
namespace Impl {

template <typename T> class Histogram : public Telemetry::Metrics::Histogram<T> {
public:
    void record(const T& value, const Telemetry::Metrics::Attrs& attrs) override { }
};

}
}
}
}

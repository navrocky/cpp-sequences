#pragma once

#include "../../../core/metrics/gauge.h"

namespace Telemetry {
namespace Stub {
namespace Metrics {
namespace Impl {

template <typename T>
class Gauge : public Telemetry::Metrics::Gauge<T> {
public:
    Gauge(const QString& name, const QString& description)
        : Telemetry::Metrics::Gauge<T>(name, description)
    {
    }

    void record(T value, const Telemetry::Metrics::Attrs& attrs = Telemetry::Metrics::Attrs()) override { };
};

}
}
}
}

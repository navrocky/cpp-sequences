#pragma once

#include "../../../core/metrics/counter.h"

namespace Telemetry {
namespace Stub {
namespace Metrics {
namespace Impl {

template <typename T>
class Counter : public Telemetry::Metrics::Counter<T> {
public:
    Counter(const QString& name, const QString& description)
        : Telemetry::Metrics::Counter<T>(name, description)
    {
    }

    void add(T d, const Telemetry::Metrics::Attrs& attrs) override { }
};

}
}
}
}

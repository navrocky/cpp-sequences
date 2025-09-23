#pragma once

#include "attrs.h"
#include "base_metric.h"

namespace Telemetry {
namespace Metrics {

template <typename T>
class Gauge : public BaseMetric {
public:
    Gauge(const QString& name, const QString& description)
        : BaseMetric(name, description)
    {
    }

    virtual void record(T value, const Attrs& attrs = Attrs()) = 0;
};

}
}

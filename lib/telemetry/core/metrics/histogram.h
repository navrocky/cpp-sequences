#pragma once

#include "attrs.h"
#include "base_metric.h"

namespace Telemetry {
namespace Metrics {

template <typename T>
class Histogram : public BaseMetric {
public:
    Histogram(const QString& name, const QString& description)
        : BaseMetric(name, description)
    {
    }

    virtual void record(const T& value, const Attrs& attrs = Attrs()) = 0;
};

}
}

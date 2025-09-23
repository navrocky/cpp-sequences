#pragma once

#include "attrs.h"
#include "base_metric.h"

namespace Telemetry {
namespace Metrics {

template <typename T>
class Counter : public BaseMetric {
public:
    Counter(const QString& name, const QString& description)
        : BaseMetric(name, description)
    {
    }
    virtual void add(T d, const Attrs& attrs = Attrs()) = 0;
    void inc(const Attrs& attrs = Attrs()) { add(1, attrs); }
};

}
}

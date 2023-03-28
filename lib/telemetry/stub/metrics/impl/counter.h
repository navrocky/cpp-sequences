#pragma once

#include "../../../core/metrics/counter.h"

namespace Telemetry {
namespace Stub {
namespace Metrics {
namespace Impl {

class Counter : public Telemetry::Metrics::Counter
{
public:
    void add(int d, const Telemetry::Metrics::Attrs& attrs) override;
};

}
}
}
}


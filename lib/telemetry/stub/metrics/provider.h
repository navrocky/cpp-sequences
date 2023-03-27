#pragma once

#include "../../core/metrics/provider.h"

namespace Telemetry {
namespace Stub {
namespace Metrics {

class Provider : public Telemetry::Metrics::Provider {
public:
    Telemetry::Metrics::CounterPtr createCounter(
        const QString& name, const QString& description, const QString& unit) const override;
};

}
}
}

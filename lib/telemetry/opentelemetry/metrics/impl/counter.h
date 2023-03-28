#pragma once

#include <opentelemetry/metrics/sync_instruments.h>
#include <opentelemetry/nostd/unique_ptr.h>

#include "../../../core/metrics/counter.h"

namespace OpenTelemetry {
namespace Metrics {
namespace Impl {

class Counter : public Telemetry::Metrics::Counter {
public:
    Counter(opentelemetry::nostd::unique_ptr<opentelemetry::metrics::Counter<uint64_t>>&& counter);

    void add(int d, const Telemetry::Metrics::Attrs& attrs) override;

private:
    opentelemetry::nostd::unique_ptr<opentelemetry::metrics::Counter<uint64_t>> counter;
};

}
}
}

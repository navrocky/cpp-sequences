#include "counter.h"

namespace OpenTelemetry {
namespace Metrics {
namespace Impl {

Counter::Counter(opentelemetry::nostd::unique_ptr<opentelemetry::metrics::Counter<uint64_t>>&& counter)
    : counter(std::move(counter))
{
}

void Counter::add(int d) { counter->Add(d); }

}
}
}

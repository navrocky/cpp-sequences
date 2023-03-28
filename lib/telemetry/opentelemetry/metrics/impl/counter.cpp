#include "counter.h"

#include "attr_iterator.h"

namespace OpenTelemetry {
namespace Metrics {
namespace Impl {

Counter::Counter(opentelemetry::nostd::unique_ptr<opentelemetry::metrics::Counter<uint64_t>>&& counter)
    : counter(std::move(counter))
{
}

void Counter::add(int d, const Telemetry::Metrics::Attrs& attrs) { counter->Add(d, AttrIterator(attrs)); }

}
}
}

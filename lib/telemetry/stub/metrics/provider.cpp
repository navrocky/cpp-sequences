#include "provider.h"

#include "impl/counter.h"

namespace Telemetry {
namespace Stub {
namespace Metrics {

Telemetry::Metrics::CounterPtr Provider::createCounter(
    const QString& name, const QString& description, const QString& unit) const
{
    return std::make_shared<Impl::Counter>();
}

}
}
}

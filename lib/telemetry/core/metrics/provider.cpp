#include "provider.h"

namespace Telemetry {
namespace Metrics {

namespace {
ProviderPtr currentInstance;
}

ProviderPtr Provider::instance() { return currentInstance; }

void Provider::setInstance(const ProviderPtr& v) { currentInstance = v; }

}
}

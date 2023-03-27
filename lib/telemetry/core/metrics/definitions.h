#pragma once

#include <memory>

namespace Telemetry {
namespace Metrics {

class Provider;
using ProviderPtr = std::shared_ptr<Provider>;

class Counter;
using CounterPtr = std::shared_ptr<Counter>;

}
}

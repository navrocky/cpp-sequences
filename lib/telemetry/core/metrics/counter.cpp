#include "counter.h"

namespace Telemetry {
namespace Metrics {

void Counter::inc() { add(1); }

}
}

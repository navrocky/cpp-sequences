#include "counter.h"

namespace Telemetry {
namespace Metrics {

void Counter::inc(const Attrs& attrs) { add(1, attrs); }

}
}

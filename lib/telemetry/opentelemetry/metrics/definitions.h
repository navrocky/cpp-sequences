#pragma once

#include <memory>

namespace OpenTelemetry {
namespace Metrics {

class PrometheusExporter;
using PrometheusExporterPtr = std::shared_ptr<PrometheusExporter>;

}
}

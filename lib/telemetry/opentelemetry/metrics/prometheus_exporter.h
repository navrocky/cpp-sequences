#pragma once

#include <QString>

namespace OpenTelemetry {
namespace Metrics {

class PrometheusExporter
{
public:
    virtual QString getMetricsAsText() = 0;
};

}
}


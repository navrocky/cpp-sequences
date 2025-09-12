#include "base_metric.h"

namespace Telemetry {
namespace Metrics {

BaseMetric::BaseMetric(const QString& name, const QString& description)
    : name(name)
    , description(description)
{
}

BaseMetric::~BaseMetric() { }

QString BaseMetric::getName() const { return name; }

QString BaseMetric::getDescription() const { return description; }
}
}

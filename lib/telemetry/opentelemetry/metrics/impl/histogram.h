#pragma once

#include <opentelemetry/metrics/sync_instruments.h>

#include "../../../core/metrics/histogram.h"
#include "attr_iterator.h"

namespace OpenTelemetry {
namespace Metrics {
namespace Impl {

template <typename T>
class Histogram : public Telemetry::Metrics::Histogram<T> {
public:
    Histogram(const QString& name, const QString& description,
        opentelemetry::nostd::unique_ptr<opentelemetry::metrics::Histogram<T>>&& histogram)
        : Telemetry::Metrics::Histogram<T>(name, description)
        , histogram(std::move(histogram))
    {
    }

    void record(const T& value, const Telemetry::Metrics::Attrs& attrs) override
    {
        histogram->Record(value, AttrIterator(attrs), opentelemetry::context::Context());
    }

private:
    opentelemetry::nostd::unique_ptr<opentelemetry::metrics::Histogram<T>> histogram;
};

}
}
}

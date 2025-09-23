#pragma once

#include <opentelemetry/metrics/sync_instruments.h>
#include <opentelemetry/nostd/unique_ptr.h>

#include "../../../core/metrics/counter.h"
#include "attr_iterator.h"

namespace OpenTelemetry {
namespace Metrics {
namespace Impl {

template <typename T>
class Counter : public Telemetry::Metrics::Counter<T> {
public:
    Counter(const QString& name, const QString& description,
        opentelemetry::nostd::unique_ptr<opentelemetry::metrics::Counter<T>>&& counter)
        : Telemetry::Metrics::Counter<T>(name, description)
        , counter(std::move(counter))
    {
    }

    void add(T d, const Telemetry::Metrics::Attrs& attrs) override { counter->Add(d, AttrIterator(attrs)); }

private:
    opentelemetry::nostd::unique_ptr<opentelemetry::metrics::Counter<uint64_t>> counter;
};

}
}
}

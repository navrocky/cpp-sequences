#pragma once

#include <opentelemetry/common/key_value_iterable.h>

#include "../../../core/metrics/attrs.h"

namespace OpenTelemetry {
namespace Metrics {
namespace Impl {

class AttrIterator : public opentelemetry::common::KeyValueIterable {
public:
    AttrIterator(const Telemetry::Metrics::Attrs& attrs);

    bool ForEachKeyValue(opentelemetry::nostd::function_ref<bool(
            opentelemetry::nostd::string_view, opentelemetry::common::AttributeValue)>
            callback) const noexcept override;

    size_t size() const noexcept override;

private:
    const Telemetry::Metrics::Attrs& attrs;
};

}
}
}

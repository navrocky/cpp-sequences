#pragma once

#include <QObject>

#include "definitions.h"

namespace Telemetry {
namespace Metrics {

class Provider {
public:
    virtual ~Provider() { }
    static ProviderPtr instance();
    static void setInstance(const ProviderPtr&);

    virtual CounterPtr<uint64_t> createUIntCounter(
        const QString& name, const QString& description = "", const QString& unit = "") const
        = 0;

    virtual HistogramPtr<double> createDoubleHistogram(const QString& name, const QString& description = "",
        const QString& unit = "", BucketAggregationPtr<double> aggregation = nullptr) const
        = 0;
};

}
}

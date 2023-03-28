#pragma once

#include <QObject>

#include "definitions.h"

namespace Telemetry {
namespace Metrics {

class Provider {
public:
    static ProviderPtr instance();
    static void setInstance(const ProviderPtr&);

    virtual CounterPtr createCounter(
        const QString& name, const QString& description = "", const QString& unit = "") const
        = 0;

    virtual HistogramPtr<double> createDoubleHistogram(
        const QString& name, const QString& description = "", const QString& unit = "") const
        = 0;
};

}
}

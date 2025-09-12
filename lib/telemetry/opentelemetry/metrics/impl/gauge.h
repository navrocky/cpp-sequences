#pragma once

#include <opentelemetry/metrics/meter.h>
#include <opentelemetry/metrics/sync_instruments.h>
#include <opentelemetry/nostd/unique_ptr.h>

#include <QMutex>

#include "../../../core/metrics/gauge.h"

namespace OpenTelemetry {
namespace Metrics {
namespace Impl {

template <typename T>
class Gauge : public Telemetry::Metrics::Gauge<T> {
public:
    Gauge(const QString& name, const QString& description,
        opentelemetry::nostd::shared_ptr<opentelemetry::metrics::ObservableInstrument>&& gauge)
        : Telemetry::Metrics::Gauge<T>(name, description)
        , gauge(std::move(gauge))
    {
        this->gauge->AddCallback(collect, this);
    }

    ~Gauge() { gauge->RemoveCallback(Gauge<int64_t>::collect, this); }

    void record(T value, const Telemetry::Metrics::Attrs& attrs) override
    {
        // FIXME: attrs not supported
        QMutexLocker lock(&mutex);
        this->value = value;
    }

private:
    static void collect(opentelemetry::metrics::ObserverResult observer, void* instance)
    {
        auto gauge = (Gauge<T>*)instance;
        auto intObserver = opentelemetry::nostd::get<
            opentelemetry::nostd::shared_ptr<opentelemetry::metrics::ObserverResultT<int64_t>>>(observer);
        QMutexLocker lock(&gauge->mutex);
        intObserver->Observe(gauge->value);
    }

    opentelemetry::nostd::shared_ptr<opentelemetry::metrics::ObservableInstrument> gauge;
    int64_t value = 0;
    QMutex mutex;
};
}
}
}

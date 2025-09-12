#pragma once

#include <memory>

namespace Telemetry {
namespace Metrics {

class Provider;
using ProviderPtr = std::shared_ptr<Provider>;

template <typename T>
class Counter;
template <typename T>
using CounterPtr = std::shared_ptr<Counter<T>>;
template <typename T>
using CounterWeakPtr = std::weak_ptr<Counter<T>>;

template <typename T>
class Histogram;
template <typename T>
using HistogramPtr = std::shared_ptr<Histogram<T>>;
template <typename T>
using HistogramWeakPtr = std::weak_ptr<Histogram<T>>;

template <typename T>
class Gauge;
template <typename T>
using GaugePtr = std::shared_ptr<Gauge<T>>;
template <typename T>
using GaugeWeakPtr = std::weak_ptr<Gauge<T>>;

template <typename T>
class BucketAggregation;
template <typename T>
using BucketAggregationPtr = std::shared_ptr<BucketAggregation<T>>;
template <typename T>
using BucketAggregationWeakPtr = std::weak_ptr<BucketAggregation<T>>;

}
}

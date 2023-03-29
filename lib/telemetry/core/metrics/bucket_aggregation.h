#pragma once

#include <vector>

namespace Telemetry {
namespace Metrics {

template <typename T> class BucketAggregation {
public:
    virtual ~BucketAggregation() = default;
};

template <typename T> class ExplicitBucketAggregation : public BucketAggregation<T> {
public:
    ExplicitBucketAggregation(const std::vector<T>& boundaries)
        : boundaries(boundaries)
    {
    }
    ExplicitBucketAggregation(std::vector<T>&& boundaries)
        : boundaries(std::move(boundaries))
    {
    }

    const std::vector<T>& getBoundaries() const { return boundaries; }

private:
    std::vector<T> boundaries;
};

}
}

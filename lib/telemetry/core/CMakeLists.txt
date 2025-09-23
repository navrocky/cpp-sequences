set(TARGET telemetry-core)

find_package(Qt5 REQUIRED COMPONENTS Core)

set(SOURCES
    metrics/attrs.h
    metrics/base_metric.cpp
    metrics/base_metric.h
    metrics/bucket_aggregation.h
    metrics/counter.h
    metrics/definitions.h
    metrics/gauge.h
    metrics/histogram.h
    metrics/provider.cpp
    metrics/provider.h
)

set(DEPS
    Qt5::Core
)

add_library(${TARGET} ${SOURCES})

target_link_libraries(${TARGET} ${DEPS})

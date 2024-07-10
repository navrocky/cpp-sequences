set(TARGET telemetry-core)

find_package(Qt5 REQUIRED COMPONENTS Core)

set(SOURCES
    metrics/definitions.h
    metrics/attrs.h
    metrics/provider.h
    metrics/provider.cpp
    metrics/counter.h
    metrics/histogram.h
    metrics/bucket_aggregation.h
    metrics/gauge.h
)

set(DEPS
    Qt5::Core
)

add_library(${TARGET} ${SOURCES})

target_link_libraries(${TARGET} ${DEPS})

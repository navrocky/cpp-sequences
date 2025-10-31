set(TARGET telemetry-opentelemetry)

find_package(Qt5 REQUIRED COMPONENTS Core)
find_package(opentelemetry-cpp CONFIG REQUIRED)
find_package(prometheus-cpp CONFIG REQUIRED)

include_directories(${OPENTELEMETRY_CPP_INCLUDE_DIRS})
include_directories(${PROMETHEUS_CPP_INCLUDE_DIRS})

set(SOURCES
    metrics/provider.h
    metrics/provider.cpp
    metrics/prometheus_exporter.h
    metrics/impl/attr_iterator.h
    metrics/impl/attr_iterator.cpp
    metrics/impl/counter.h
    metrics/impl/histogram.h
    metrics/impl/gauge.h
    metrics/impl/prometheus_exporter.h
    metrics/impl/prometheus_exporter.cpp
)

set(DEPS
    Qt5::Core
    ${OPENTELEMETRY_CPP_LIBRARIES}
    ${PROMETHEUS_CPP_LIBRARIES}
    telemetry-core
)

add_library(${TARGET} ${SOURCES})

target_link_libraries(${TARGET} ${DEPS})

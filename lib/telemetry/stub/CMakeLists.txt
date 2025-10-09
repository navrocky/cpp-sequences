set(TARGET telemetry-stub)

find_package(Qt5 REQUIRED COMPONENTS Core)

set(SOURCES
    metrics/provider.h
    metrics/provider.cpp
    metrics/impl/counter.h
    metrics/impl/histogram.h
    metrics/impl/gauge.h
)

set(DEPS
    Qt5::Core
    telemetry-core
)

add_library(${TARGET} ${SOURCES})

target_link_libraries(${TARGET} ${DEPS})

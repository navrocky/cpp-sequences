set(TARGET signer-app)

set(QT5_COMPONENTS Core Concurrent)

set(SOURCES
  services/key_container_metrics_service.cpp
  services/key_container_metrics_service.h
)

set(DEPS
    Qt5::Core
    Qt5::Concurrent
)

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})
add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

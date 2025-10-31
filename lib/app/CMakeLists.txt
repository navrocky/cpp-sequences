set(TARGET signer-app)

set(QT5_COMPONENTS Core Concurrent)

set(SOURCES
  common/crypto_key_container_adapter.cpp
  common/crypto_key_container_adapter.h
  services/definitions.h
  services/key_container_metrics_service.cpp
  services/key_container_metrics_service.h
  services/sign_metrics_service.cpp
  services/sign_metrics_service.h
)

set(DEPS
    Qt5::Core
    Qt5::Concurrent
)

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})
add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

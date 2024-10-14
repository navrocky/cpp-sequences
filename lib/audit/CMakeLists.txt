set(TARGET signer-audit)

set(QT5_COMPONENTS Core)

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})

set(SOURCES
  definitions.h
  log.cpp
  log.h
  logger_log_backend.cpp
  logger_log_backend.h
)

set(DEPS
    Qt5::Core
)

add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

set(TARGET signer-audit)

set(QT5_COMPONENTS Core Network Concurrent)

set(SOURCES
  action_descriptor.cpp
  action_descriptor.h
  api_log_backend.cpp
  api_log_backend.h
  common_attrs.cpp
  common_attrs.h
  definitions.h
  log.cpp
  log.h
  logger_log_backend.cpp
  logger_log_backend.h
)

set(DEPS
    Qt5::Core
    Qt5::Network
    Qt5::Concurrent
)

if(USE_SQL_STORAGE)
    set(SOURCES ${SOURCES}
        sql_log_backend.h
        sql_log_backend.cpp
    )
    set(QT5_COMPONENTS ${QT5_COMPONENTS} Sql)
    set(DEPS ${DEPS}
        Qt5::Sql
        signer-db-sql
    )
endif()

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})
add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

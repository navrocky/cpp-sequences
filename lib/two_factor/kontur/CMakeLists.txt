set(TARGET signer-two-factor-kontur)

set(SOURCES
  client.cpp
  client.h
  definitions.h
  mem/user_mapping_repository.cpp
  mem/user_mapping_repository.h
  service.cpp
  service.h
  user_mapping_repository.h
)

set(QT5_COMPONENTS Core)

if(USE_SQL_STORAGE)
  set(SOURCES ${SOURCES}
    sql/user_mapping_repository.cpp
    sql/user_mapping_repository.h
  )
  set(QT5_COMPONENTS ${QT5_COMPONENTS} Sql)
  set(DEPS ${DEPS}
    Qt5::Sql
    signer-db-sql
  )
endif()

if(USE_REDIS_STORAGE)
  set(SOURCES ${SOURCES}
    redis/user_mapping_repository.cpp
    redis/user_mapping_repository.h
  )
  set(DEPS ${DEPS}
    signer-db-redis
  )
endif()

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})

add_library(${TARGET} ${SOURCES})

target_link_libraries(${TARGET}
  Qt5::Core
  signer-core
  ${DEPS}
)

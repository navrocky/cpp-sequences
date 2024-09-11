set(TARGET signer-db)

set(QT5_COMPONENTS Core)

set(SOURCES
    definitions.h
    data_migration.h
    data_migration.cpp
    connection_pool.h
    connection.h
    migration_executor.h
)

set(DEPS
    Qt5::Core
)

add_subdirectory(mem)

if(USE_REDIS_STORAGE)
add_subdirectory(redis)
endif()

if(USE_SQL_STORAGE)
    add_subdirectory(sql)
    set(DEPS ${DEPS}
    )
endif()

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})
add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})
add_coverage(${TARGET})

set(TARGET signer-db-redis)

set(QT5_COMPONENTS Core)

find_package(hiredis)

include_directories(${HIREDIS_INCLUDE_DIRS})

set(SOURCES
    migration.h
    migration_executor.h
    migration_executor.cpp
    tools.h
    tools.cpp
    migrations.h
    migrations.cpp
    connection.h
    connection.cpp
    context.h
    context.cpp
    executor.h
    executor.cpp
)

set(DEPS
    Qt5::Core
    ${HIREDIS_LIBRARIES}
    signer-db
)

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})
add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

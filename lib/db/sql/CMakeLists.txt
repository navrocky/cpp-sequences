set(TARGET signer-db-sql)

set(QT5_COMPONENTS Core Sql)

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
    builder.h
    builder.cpp
)

set(DEPS
    Qt5::Core
    Qt5::Sql
    signer-db
)

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})
add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

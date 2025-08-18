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
    migrations/202405031200_initial.h
    migrations/202410031200_add_cp_dss_cert_meta.h
    migrations/202410111200_add_container_type.h
    migrations/202508071200_add_kontur_user_id_mapping.h
)

set(DEPS
    Qt5::Core
    Qt5::Sql
    signer-db
)

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})
add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

set(TARGET signer-key-containers)

set(SOURCES
    definitions.h
    users_info.h
    users_info.cpp
    key_containers.h
    key_containers.cpp
    mem_key_container_files_repository.cpp
    mem_key_container_files_repository.h
    mem_key_containers_repository.cpp
    mem_key_containers_repository.h
    mem_users_info_repository.cpp
    mem_users_info_repository.h
)

set(QT5_COMPONENTS Core Sql)

set(DEPS
    Qt5::Core
    Qt5::Sql
    signer-auth
    QuaZip::QuaZip
)

if(USE_SQL_STORAGE)
    set(SOURCES ${SOURCES}
        sql_key_containers_repository.h
        sql_key_containers_repository.cpp
        sql_users_info_repository.h
        sql_users_info_repository.cpp
        sql_key_container_files_repository.h
        sql_key_container_files_repository.cpp
    )
    set(DEPS ${DEPS}
        signer-db-sql
    )
endif()

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})
add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

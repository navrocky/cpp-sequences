set(TARGET signer-key-containers)

set(SOURCES
    definitions.h
    users_info.h
    users_info.cpp
    key_containers.h
    key_containers.cpp
    mem/key_container_files_repository.cpp
    mem/key_container_files_repository.h
    mem/key_containers_repository.cpp
    mem/key_containers_repository.h
    mem/users_info_repository.cpp
    mem/users_info_repository.h
)

set(QT5_COMPONENTS Core)

set(DEPS
    Qt5::Core
    QuaZip::QuaZip
    signer-auth
    signer-audit
)

if(USE_SQL_STORAGE)
    set(SOURCES ${SOURCES}
        sql/key_containers_repository.h
        sql/key_containers_repository.cpp
        sql/users_info_repository.h
        sql/users_info_repository.cpp
        sql/key_container_files_repository.h
        sql/key_container_files_repository.cpp
    )
    set(QT5_COMPONENTS ${QT5_COMPONENTS} Sql)
    set(DEPS ${DEPS}
        Qt5::Sql
        signer-db-sql
    )
endif()

if(USE_REDIS_STORAGE)
    set(SOURCES ${SOURCES}
        redis/users_info_repository.h
        redis/users_info_repository.cpp
        redis/key_containers_repository.h
        redis/key_containers_repository.cpp
        redis/key_container_files_repository.h
        redis/key_container_files_repository.cpp
    )
    set(DEPS ${DEPS}
        signer-db-redis
    )
endif()

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})
add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

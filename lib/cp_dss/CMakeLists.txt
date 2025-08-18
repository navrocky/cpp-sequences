set(TARGET signer-cp-dss)

set(QT5_COMPONENTS Core)

set(SOURCES
    cert_meta_repository.cpp
    cert_meta_repository.h
    certificates_service.cpp
    certificates_service.h
    definitions.h
    documents_service.cpp
    documents_service.h
    keys_service.cpp
    keys_service.h
    mem/cert_meta_repository.cpp
    mem/cert_meta_repository.h
    model.h
    policy_service.cpp
    policy_service.h
    tools.cpp
    tools.h
)

set(DEPS
    Qt5::Core
)

if(USE_SQL_STORAGE)
    set(SOURCES ${SOURCES}
        sql/cert_meta_repository.h
        sql/cert_meta_repository.cpp
    )
    set(QT5_COMPONENTS ${QT5_COMPONENTS} Sql)
    set(DEPS ${DEPS}
        Qt5::Sql
        signer-db-sql
    )
endif()

if(USE_REDIS_STORAGE)
    set(SOURCES ${SOURCES}
        redis/cert_meta_repository.h
        redis/cert_meta_repository.cpp
    )
    set(DEPS ${DEPS}
        signer-db-redis
    )
endif()

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})
add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

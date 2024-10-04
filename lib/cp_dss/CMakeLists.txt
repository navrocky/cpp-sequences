set(TARGET signer-cp-dss)

set(QT5_COMPONENTS Core)

set(SOURCES
    definitions.h
    cert_meta_repository.h
    cert_meta_repository.cpp
    certificates_service.h
    certificates_service.cpp
    documents_service.h
    documents_service.cpp
    mem/cert_meta_repository.h
    mem/cert_meta_repository.cpp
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

set(TARGET signer-test)

set(QT5_COMPONENTS Core)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror=suggest-override")

add_definitions(-DRESOURCES_DIR=${CMAKE_CURRENT_SOURCE_DIR}/resources -DBUILD_DIR=${CMAKE_BINARY_DIR})

set(SOURCES
    main.cpp
    mocks/mocked_audit_log_backend.cpp
    mocks/mocked_audit_log_backend.h
    mocks/mocked_crypto.cpp
    mocks/mocked_crypto.h
    mocks/mocked_entities.cpp
    mocks/mocked_entities.h
    mocks/mocked_http_server.cpp
    mocks/mocked_http_server.h
    mocks/mocked_key_container_files_validator.cpp
    mocks/mocked_key_container_files_validator.h
    mocks/mocked_roles_repository.cpp
    mocks/mocked_roles_repository.h
    mocks/test_module.cpp
    mocks/test_module.h
    tests/audit_log_test.cpp
    tests/config_test.cpp
    tests/crypto_test.cpp
    tests/integration_test.cpp
    tests/key_container_files_repo_test.cpp
    tests/key_containers_repo_test.cpp
    tests/key_containers_test.cpp
    tests/kontur_user_mapping_repo_test.cpp
    tests/openid_test.cpp
    tests/tools_test.cpp
    tests/users_info_repo_test.cpp
    tests/xml_sign_test.cpp
    tests/xml_test.cpp
    tests/xml_transform_test.cpp
    tools.cpp
    tools.h
)

set(DEPS
    Qt5::Core
    http-server
    pthread
    signer-config
    signer-xml
    signer-db-mem
    signer-key-containers
    signer-openid
    signer-two-factor
    signer-app
    signer-logger
)

if(USE_OPENTELEMETRY)
    set(DEPS ${DEPS} telemetry-opentelemetry)
else()
    set(DEPS ${DEPS} telemetry-stub)
endif()

if(USE_CRYPTOPRO_DSS)
    set(DEPS ${DEPS}
        signer-cp-dss
    )
    set(SOURCES ${SOURCES}
        tests/cp_dss_cert_meta_repo_test.cpp
    )
endif()

if(USE_SQL_STORAGE)
    set(SOURCES ${SOURCES}
        tests/db_test.cpp
        tests/sql_builder_test.cpp
    )
    set(DEPS ${DEPS} Qt5::Sql)
    set(QT5_COMPONENTS ${QT5_COMPONENTS} Sql)
endif()

if(USE_REDIS_STORAGE)
    set(SOURCES ${SOURCES}
        tests/redis_test.cpp
    )
    set(DEPS ${DEPS} signer-db-redis)
endif()

if(USE_OPENSSL)
    set(SOURCES ${SOURCES} tests/openssl_test.cpp)
    set(DEPS ${DEPS} signer-crypto-openssl)
    add_definitions(-DUSE_OPENSSL)
endif()

if(USE_CRYPTOPRO)
    find_package(CAPILite REQUIRED)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DUNIX -DHAVE_LIMITS_H -D_COMPACT -DHAVE_STDINT_H -DSIZEOF_VOID_P=8 -DIGNORE_LEGACY_FORMAT_MESSAGE_MSG")
    set(SOURCES ${SOURCES} tests/cryptopro_test.cpp)
    set(DEPS ${DEPS} signer-crypto-cryptopro)
    add_definitions(-DUSE_CRYPTOPRO)
    include_directories(${CAPILite_INCLUDE_DIR})
endif()

if(USE_NOTARIUS)
    set(SOURCES ${SOURCES} tests/notarius_test.cpp)
    set(DEPS ${DEPS} signer-notarius)
endif()

if(USE_OPENSSL AND USE_CRYPTOPRO)
    set(SOURCES ${SOURCES} tests/cross_test.cpp)
endif()

if(USE_SQL_STORAGE)
    set(DEPS ${DEPS}
        signer-db-sql
    )
endif()

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})
add_executable(${TARGET} ${SOURCES}
    mocks/mocked_two_factor_service.h mocks/mocked_two_factor_service.cpp
    mocks/mocked_sign_metrics_service.h mocks/mocked_sign_metrics_service.cpp)
target_link_libraries(${TARGET} ${DEPS})
add_coverage(${TARGET})

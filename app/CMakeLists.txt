set(TARGET signer)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
include_directories(${CMAKE_CURRENT_BINARY_DIR})

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 REQUIRED COMPONENTS Core LinguistTools Concurrent)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror=suggest-override -Werror=inconsistent-missing-override")

set(TS_FILES )

include_directories(${CMAKE_CURRENT_SOURCE_DIR})

set(SOURCES
    main.cpp
    common/config_loader.h
    common/config_loader.cpp
    common/banner.h
    common/banner.cpp
    common/system_signal_handler.h
    common/system_signal_handler.cpp
    common/graceful_shutdown.h
    common/graceful_shutdown.cpp
    common/crypto_key_container_adapter.h
    common/crypto_key_container_adapter.cpp
    http/requests_watch_dog.h
    http/requests_watch_dog.cpp
    http/definitions.h
    http/request_handler.h
    http/request_handler.cpp
    http/controller.h
    http/controller.cpp
    http/api_controller.h
    http/api_controller.cpp
    http/base_static_controller.h
    http/base_static_controller.cpp
    http/middleware.h
    http/middleware.cpp
    http/server.h
    http/server.cpp
    http/tools.h
    http/tools.cpp
    http/parameters.h
    http/parameters.cpp

    configuration/app.h
    configuration/app.cpp
    configuration/logger.cpp
    configuration/telemetry.h
    configuration/telemetry.cpp
    configuration/storages.h
    configuration/storages.cpp
    controllers/main_page_controller.h
    controllers/main_page_controller.cpp
    controllers/api_v1_controller.h
    controllers/api_v1_controller.cpp
    controllers/api_v2_controller.h
    controllers/api_v2_controller.cpp
    controllers/healthcheck_controller.h
    controllers/healthcheck_controller.cpp
    controllers/swagger_controller.h
    controllers/swagger_controller.cpp
    controllers/static_controller.h
    controllers/static_controller.cpp
    controllers/api_v3/audit_controller.h
    controllers/api_v3/audit_controller.cpp
    controllers/api_v3/key_containers_controller.h
    controllers/api_v3/key_containers_controller.cpp
    controllers/cp_dss/certs_controller.h
    controllers/cp_dss/certs_controller.cpp
    controllers/cp_dss/policy_controller.h
    controllers/cp_dss/policy_controller.cpp
    controllers/cp_dss/serialization.h
    controllers/cp_dss/serialization.cpp
    controllers/cp_dss/keys_controller.h
    controllers/cp_dss/keys_controller.cpp
    controllers/cp_dss/documents_controller.h
    controllers/cp_dss/documents_controller.cpp
    controllers/cp_dss/common.h
    auth/basic_auth_middleware.h
    auth/basic_auth_middleware.cpp
    auth/check_protected_middleware.h
    auth/check_protected_middleware.cpp
    auth/oauth2_middleware.h
    auth/oauth2_middleware.cpp
)

set(DEPS
    signer-xml
    yaml-cpp
    http-server
    telemetry-core
    signer-logger
    signer-auth
    signer-db-mem
    signer-key-containers
    signer-openid
    signer-templates
    signer-cp-dss
)

if(USE_OPENSSL)
    set(DEPS ${DEPS} signer-crypto-openssl)
    add_definitions(-DUSE_OPENSSL)
endif()

if(USE_CRYPTOPRO)
    set(DEPS ${DEPS} signer-crypto-cryptopro)
    add_definitions(-DUSE_CRYPTOPRO)
endif()

if(USE_OPENTELEMETRY)
    set(DEPS ${DEPS} telemetry-opentelemetry)
else()
    set(DEPS ${DEPS} telemetry-stub)
endif()

if(USE_DEBUG_TOOLS)
    set(SOURCES ${SOURCES}
        controllers/debug_controller.h
        controllers/debug_controller.cpp
    )
endif()

if(USE_SQL_STORAGE)
    set(DEPS ${DEPS} signer-db-sql)
endif()

qt5_add_resources(RESOURCES resources/static.qrc)

set_source_files_properties(resources/static.qrc PROPERTIES QT_SKIP_QUICKCOMPILER 1)

add_executable(${TARGET}
    ${SOURCES}
    ${RESOURCES}
    ${TS_FILES}
)
target_link_libraries(${TARGET} Qt5::Core Qt5::Concurrent ${DEPS})

qt5_create_translation(QM_FILES ${CMAKE_SOURCE_DIR} ${TS_FILES})

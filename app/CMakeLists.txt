set(TARGET signer)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
include_directories(${CMAKE_CURRENT_BINARY_DIR})

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 REQUIRED COMPONENTS Core LinguistTools Concurrent)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror=suggest-override")
if (CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror=inconsistent-missing-override")
endif()

set(TS_FILES )

include_directories(${CMAKE_CURRENT_SOURCE_DIR})

set(SOURCES
    common/app_reloader.cpp
    common/app_reloader.h
    common/banner.cpp
    common/banner.h
    common/config_change_detector.cpp
    common/config_change_detector.h
    common/config_loader.cpp
    common/config_loader.h
    common/graceful_shutdown.cpp
    common/graceful_shutdown.h
    common/system_signal_handler.cpp
    common/system_signal_handler.h
    configuration/app.cpp
    configuration/app.h
    configuration/logger.cpp
    configuration/storages.cpp
    configuration/storages.h
    configuration/telemetry.cpp
    configuration/telemetry.h
    configuration/two_factor.cpp
    configuration/two_factor.h
    controllers/api_v1_controller.cpp
    controllers/api_v1_controller.h
    controllers/api_v2_controller.cpp
    controllers/api_v2_controller.h
    controllers/api_v3/audit_controller.cpp
    controllers/api_v3/audit_controller.h
    controllers/api_v3/crypto_controller.cpp
    controllers/api_v3/crypto_controller.h
    controllers/api_v3/key_containers_controller.cpp
    controllers/api_v3/key_containers_controller.h
    controllers/common.cpp
    controllers/common.h
    controllers/healthcheck_controller.cpp
    controllers/healthcheck_controller.h
    controllers/main_page_controller.cpp
    controllers/main_page_controller.h
    controllers/static_controller.cpp
    controllers/static_controller.h
    controllers/swagger_controller.cpp
    controllers/swagger_controller.h
    http/api_controller.cpp
    http/api_controller.h
    http/base_static_controller.cpp
    http/base_static_controller.h
    http/controller.cpp
    http/controller.h
    http/definitions.h
    http/middleware.cpp
    http/middleware.h
    http/parameters.cpp
    http/parameters.h
    http/request_handler.cpp
    http/request_handler.h
    http/server.cpp
    http/server.h
    http/tools.cpp
    http/tools.h
    main.cpp
    middlewares/audit_middleware.cpp
    middlewares/audit_middleware.h
    middlewares/basic_auth_middleware.cpp
    middlewares/basic_auth_middleware.h
    middlewares/check_protected_middleware.cpp
    middlewares/check_protected_middleware.h
    middlewares/client_info_middleware.cpp
    middlewares/client_info_middleware.h
    middlewares/oauth2_middleware.cpp
    middlewares/oauth2_middleware.h
)

set(DEPS
    signer-xml
    yaml-cpp
    http-server
    telemetry-core
    signer-config
    signer-logger
    signer-auth
    signer-db-mem
    signer-key-containers
    signer-openid
    signer-templates
    signer-two-factor
    signer-app
)

if(USE_CRYPTOPRO_DSS)
    set(DEPS ${DEPS}
        signer-cp-dss
    )
    set(SOURCES ${SOURCES}
        controllers/cp_dss/certs_controller.cpp
        controllers/cp_dss/certs_controller.h
        controllers/cp_dss/common.h
        controllers/cp_dss/documents_controller.cpp
        controllers/cp_dss/documents_controller.h
        controllers/cp_dss/keys_controller.cpp
        controllers/cp_dss/keys_controller.h
        controllers/cp_dss/policy_controller.cpp
        controllers/cp_dss/policy_controller.h
        controllers/cp_dss/serialization.cpp
        controllers/cp_dss/serialization.h
    )
endif()

if(USE_NOTARIUS)
    set(SOURCES ${SOURCES}
        controllers/notarius_controller.cpp
        controllers/notarius_controller.h
    )
    set(DEPS ${DEPS}
        signer-notarius
    )
endif()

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

install(TARGETS ${TARGET} RUNTIME DESTINATION bin)
install(FILES package/signer.service DESTINATION /usr/lib/systemd/system/)
install(FILES ../config_example.yml DESTINATION /etc/signer/)

set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}/packages")
set(CPACK_PACKAGE_NAME "signer")
if(BUILD_VARIANT)
  set(FULL_VERSION "${APP_VERSION}-${BUILD_VARIANT}")
else()
  set(FULL_VERSION "${APP_VERSION}")
endif()
set(CPACK_PACKAGE_FILE_NAME "${CPACK_PACKAGE_NAME}-${FULL_VERSION}")
set(CPACK_DEBIAN_PACKAGE_VERSION "${FULL_VERSION}")
set(CPACK_PACKAGE_VENDOR "RNDSOFT LLC")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "The service providing cryptographic functions via HTTP REST protocol implemented with the help of certified cryptographic encryption systems.")
set(CPACK_PACKAGE_CONTACT "Vladislav Navrocky <vnavrotskiy@rnds.pro>")
set(CPACK_DEBIAN_PACKAGE_DEPENDS "libxml2,libqt5core5a,libqt5concurrent5,libqt5network5,\
libqt5sql5,libqt5sql5-psql,libqt5sql5-sqlite,libgost-astra,pcscd,libhiredis0.14,\
lsb-cprocsp-rdr-64,lsb-cprocsp-capilite-64")
set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
set(CPACK_DEBIAN_PACKAGE_HOMEPAGE "https://esia.pro/klyuchnik")
set(CPACK_DEBIAN_PACKAGE_PROVIDES "signer")
set(CPACK_GENERATOR "DEB")

if(USE_BSIGN)
    set(CPACK_PRE_BUILD_SCRIPTS ${CMAKE_SOURCE_DIR}/cmake/cpackBSign.cmake)
endif()

include(CPack)

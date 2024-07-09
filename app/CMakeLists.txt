set(TARGET signer)

#set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror=suggest-override")

# strip binary when release
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -s")

set(CMAKE_INCLUDE_CURRENT_DIR ON)
include_directories(${CMAKE_CURRENT_BINARY_DIR})

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 REQUIRED COMPONENTS Core LinguistTools Concurrent)

set(TS_FILES signer_ru_RU.ts)

include_directories(${CMAKE_CURRENT_SOURCE_DIR})

set(SOURCES
    main.cpp
    common/config_loader.h
    common/config_loader.cpp
    common/options.h
    common/options.cpp
    common/banner.h
    common/banner.cpp
    common/system_signal_handler.h
    common/system_signal_handler.cpp
    common/graceful_shutdown.h
    common/graceful_shutdown.cpp
    common/request_handler.h
    common/request_handler.cpp
    common/http_controller.h
    common/http_controller.cpp
    common/api_controller.h
    common/api_controller.cpp
    common/base_static_controller.h
    common/base_static_controller.cpp
    common/requests_watch_dog.h
    common/requests_watch_dog.cpp
    configuration/app.h
    configuration/app.cpp
    configuration/logger.cpp
    configuration/telemetry.h
    configuration/telemetry.cpp
    configuration/http_server.h
    configuration/http_server.cpp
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
)

set(DEPS
    signer-xml
    yaml-cpp
    http-server
    telemetry-core
    signer-logger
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

qt5_add_resources(RESOURCES resources/static.qrc)

set_source_files_properties(resources/static.qrc PROPERTIES QT_SKIP_QUICKCOMPILER 1)

#find_package(Qt5QuickCompiler)
#qtquick_compiler_skip_resources(resources/static.qrc)

add_executable(${TARGET}
    ${SOURCES}
    ${RESOURCES}
    ${TS_FILES}
)
target_link_libraries(${TARGET} Qt5::Core Qt5::Concurrent ${DEPS})

qt5_create_translation(QM_FILES ${CMAKE_SOURCE_DIR} ${TS_FILES})

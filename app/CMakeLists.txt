set(TARGET signer)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror=suggest-override")

# strip binary when release
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -s")

set(CMAKE_INCLUDE_CURRENT_DIR ON)
include_directories(${CMAKE_CURRENT_BINARY_DIR})

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 REQUIRED COMPONENTS Core LinguistTools Concurrent)

set(TS_FILES signer_ru_RU.ts)

set(SOURCES
    main.cpp
    config_loader.h
    config_loader.cpp
    base_request_handler.h
    base_request_handler.cpp
    request_handler.h
    request_handler.cpp
    banner.h
    banner.cpp
    telemetry.h
    telemetry.cpp
)

set(DEPS
    signer-xml
    yaml-cpp
    http-server
    telemetry-core
)

if(USE_CRYPTOPRO)
    set(DEPS ${DEPS} signer-crypto-cryptopro)
    add_definitions(-DUSE_CRYPTOPRO)
endif()

if(USE_OPENTELEMETRY)
    set(DEPS ${DEPS} telemetry-opentelemetry)
else()
    set(DEPS ${DEPS} telemetry-stub)
endif()

add_executable(${TARGET}
    ${SOURCES}
    ${TS_FILES}
)
target_link_libraries(${TARGET} Qt5::Core Qt5::Concurrent ${DEPS})

qt5_create_translation(QM_FILES ${CMAKE_SOURCE_DIR} ${TS_FILES})

set(TARGET signer-test)

find_package(Qt5 REQUIRED COMPONENTS Core)

add_definitions(-DRESOURCES_DIR=${CMAKE_CURRENT_SOURCE_DIR}/resources -DBUILD_DIR=${CMAKE_BINARY_DIR})

set(SOURCES
    main.cpp
    tools.h
    tools.cpp
    tests/xml_test.cpp
    tests/xml_transform_test.cpp
    tests/config_test.cpp
    tests/xml_sign_test.cpp
)

set(DEPS
    signer-xml
)

if(USE_OPENSSL)
    set(SOURCES ${SOURCES} tests/openssl_test.cpp)
    set(DEPS ${DEPS} signer-crypto-openssl)
    add_definitions(-DUSE_OPENSSL)
endif()

if(USE_CRYPTOPRO)
    set(SOURCES ${SOURCES} tests/cryptopro_test.cpp)
    set(DEPS ${DEPS} signer-crypto-cryptopro)
    add_definitions(-DUSE_CRYPTOPRO)
endif()

if(USE_OPENSSL AND USE_CRYPTOPRO)
    set(SOURCES ${SOURCES} tests/cross_test.cpp)
endif()

add_executable(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} Qt5::Core ${DEPS})

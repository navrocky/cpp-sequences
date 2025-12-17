set(TARGET signer-integration-test)

find_package(Qt5 REQUIRED COMPONENTS Core Network)

add_definitions(-DRESOURCES_DIR=${CMAKE_CURRENT_SOURCE_DIR}/resources -DBUILD_DIR=${CMAKE_BINARY_DIR})

set(SOURCES
    main.cpp
    tools.h
    tools.cpp
    tests/logging_test.cpp
    tests/gracefull_shutdown_test.cpp
    tests/crypto_test.cpp
    tests/errors_test.cpp
    tests/api_v1_test.cpp
    tests/app_reloading_test.cpp
    tests/key_containers_test.cpp
    tests/ssl_test.cpp
    tests/controllers_test.cpp
)

set(DEPS
    signer-core
)

if(USE_NOTARIUS)
    set(SOURCES ${SOURCES}
        tests/notarius_test.cpp
    )
    set(DEPS ${DEPS}
        signer-notarius
    )
endif()

add_executable(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} Qt5::Core Qt5::Network ${DEPS})

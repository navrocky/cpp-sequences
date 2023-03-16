set(TARGET signer-test)

#include_directories(${CMAKE_CURRENT_BINARY_DIR})
find_package(Qt5 REQUIRED COMPONENTS Core)

set(SOURCES
    main.cpp
    canonicalize_test.cpp
)

add_executable(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} signer-lib Qt5::Core)

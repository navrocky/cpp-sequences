set(TARGET signer-core)

find_package(Qt5 REQUIRED COMPONENTS Core)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror=suggest-override")

set(SOURCES
    exception.h
    exception.cpp
    implicit_shareable.h
    finalize.h
    config.h
    config.cpp
    yaml_tools.h
    yaml_tools.cpp
)

add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} Qt5::Core yaml-cpp)

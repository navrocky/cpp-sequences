set(TARGET signer-core)

find_package(Qt5 REQUIRED COMPONENTS Core)

set(SOURCES
    exception.h
    exception.cpp
    implicit_shareable.h
    finalize.h
)

add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} Qt5::Core)

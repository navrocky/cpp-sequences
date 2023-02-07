set(TARGET signer-lib)

find_package(Qt5 REQUIRED COMPONENTS Core)

find_package(LibXml2 REQUIRED)
include_directories(${LIBXML2_INCLUDE_DIR})

set(SOURCES
    canonicalize.h
    canonicalize.cpp
)

add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} Qt5::Core)

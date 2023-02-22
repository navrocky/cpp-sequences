set(TARGET signer-xml)

find_package(Qt5 REQUIRED COMPONENTS Core)

find_package(LibXml2 REQUIRED)
include_directories(${LIBXML2_INCLUDE_DIR})

set(SOURCES
    init.h
    init.cpp
    document.h
    document.cpp
    element.h
    element.cpp
    string.h
    string.cpp
    signer.h
    smev3_signer.h
    smev3_signer.cpp
    smev3_transform.h
    smev3_transform.cpp
    writer.h
    writer.cpp
)

add_library(${TARGET} ${SOURCES})

target_link_libraries(${TARGET}
    Qt5::Core
    ${LIBXML2_LIBRARIES}
    signer-core
    signer-crypto
)

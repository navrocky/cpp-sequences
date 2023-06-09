set(TARGET signer-xml)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror=suggest-override")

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
    namespace.h
    namespace.cpp
    string.h
    string.cpp
    signer.h
    smev3_signer.h
    smev3_signer.cpp
    writer.h
    writer.cpp
    xpath.h
    xpath.cpp
    tools.h
    tools.cpp
    transform.h
    transform.cpp
    c14n_transform.h
    c14n_transform.cpp
    smev3_transform.h
    smev3_transform.cpp
    remove_formatting_transform.h
    remove_formatting_transform.cpp
    simple_parser.h
    simple_parser.cpp
)

add_library(${TARGET} ${SOURCES})

target_link_libraries(${TARGET}
    Qt5::Core
    ${LIBXML2_LIBRARIES}
    signer-core
    signer-crypto
)

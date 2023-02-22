set(TARGET signer-test)

#include_directories(${CMAKE_CURRENT_BINARY_DIR})
find_package(Qt5 REQUIRED COMPONENTS Core)

set(SOURCES
    main.cpp
    tools.h
    tools.cpp
    tests/xml_test.cpp
    tests/xml_transform_test.cpp
)

qt5_add_resources(SOURCES resources/resources.qrc)

add_executable(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} signer-xml Qt5::Core)


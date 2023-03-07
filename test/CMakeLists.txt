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

set(DEPS
    signer-xml
)

if(USE_CRYPTOPRO)
    set(SOURCES ${SOURCES} tests/cryptopro_test.cpp)
    set(DEPS ${DEPS} signer-crypto-cryptopro)
endif()

qt5_add_resources(SOURCES resources/resources.qrc)

add_executable(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} Qt5::Core ${DEPS})


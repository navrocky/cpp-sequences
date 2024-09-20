set(TARGET signer-templates)

set(QT5_COMPONENTS Core)

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})

#set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror=suggest-override")

set(CMAKE_AUTOMOC ON)

set(SOURCES
    template.h
    template.cpp
)

set(DEPS
    Qt5::Core
    mstch
)

add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

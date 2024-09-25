set(TARGET signer-cp-dss)

set(QT5_COMPONENTS Core)

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})

set(SOURCES
    definitions.h
    certificates_service.h
    certificates_service.cpp
)

set(DEPS
    Qt5::Core
)

add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

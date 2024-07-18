set(TARGET signer-db-mem)

set(QT5_COMPONENTS Core)

set(SOURCES
    connection.h
    connection.cpp
)

set(DEPS
    Qt5::Core
    signer-db
)

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})
add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

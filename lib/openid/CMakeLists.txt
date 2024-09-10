set(TARGET signer-openid)

set(QT5_COMPONENTS Core)

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})

set(SOURCES
    jwt_token.h
    jwt_token.cpp
    client.h
    client.cpp
    http_client.h
    http_client.cpp
)

set(DEPS
    Qt5::Core
)

add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

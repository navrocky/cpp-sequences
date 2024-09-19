set(TARGET signer-openid)

set(QT5_COMPONENTS Core Network)

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})

set(SOURCES
    jwt_token.h
    jwt_token.cpp
    client.h
    client.cpp
    http_client.h
    http_client.cpp
    jwt_token_validator.h
    jwt_token_validator.cpp
)

set(DEPS
    Qt5::Core
    Qt5::Network
    signer-crypto
)

add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

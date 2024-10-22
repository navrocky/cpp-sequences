set(TARGET signer-openid)

set(QT5_COMPONENTS Core Network)

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})

set(SOURCES
    definitions.h
    jwt_token.h
    jwt_token.cpp
    client.h
    client.cpp
    jwt_token_validator.h
    jwt_token_validator.cpp
    configuration_service.h
    configuration_service.cpp
    configuration.h
    configuration.cpp
)

set(DEPS
    Qt5::Core
    Qt5::Network
    signer-crypto
)

add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

set(TARGET signer-crypto)

find_package(Qt5 REQUIRED COMPONENTS Core)

set(SOURCES
    definitions.h
    openssl/provider.h
    openssl/provider.cpp
    openssl/signer.h
    openssl/signer.cpp
)

add_library(${TARGET} ${SOURCES})

target_link_libraries(${TARGET}
    Qt5::Core
    signer-core
)

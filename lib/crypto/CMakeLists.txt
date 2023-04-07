set(TARGET signer-crypto)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror=suggest-override")

find_package(Qt5 REQUIRED COMPONENTS Core)

if(USE_CRYPTOPRO)
    add_subdirectory(cryptopro)
endif()

set(SOURCES
    definitions.h
    provider_factory.h
    provider_factory.cpp
    provider.h
    provider.cpp
    signer.h
    cms_signer.h
    digest.h
    digest.cpp
    cert_info_fetcher.h
    openssl/provider.h
    openssl/provider.cpp
)

add_library(${TARGET} ${SOURCES})

target_link_libraries(${TARGET}
    Qt5::Core
    signer-core
)

set(TARGET signer-crypto)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror=suggest-override")

find_package(Qt5 REQUIRED COMPONENTS Core)

set(SOURCES
    asn1_parser.cpp
    asn1_parser.h
    blob_format_detector.cpp
    blob_format_detector.h
    cert_info_fetcher.h
    cms_signer.h
    definitions.h
    digest.cpp
    digest.h
    key_containers.h
    pem_parser.cpp
    pem_parser.h
    provider.h
    provider_factory.cpp
    provider_factory.h
    signer.h
    tools.cpp
    tools.h
)

if(USE_CRYPTOPRO_DSS)
    set(SOURCES ${SOURCES}
        cp_dss.h
    )
endif()


if(USE_OPENSSL)
    add_subdirectory(openssl)
endif()

if(USE_CRYPTOPRO)
    add_subdirectory(cryptopro)
endif()

add_library(${TARGET} ${SOURCES}
    cryptopro/impl/license_metrics_service.h cryptopro/impl/license_metrics_service.cpp)

target_link_libraries(${TARGET}
    Qt5::Core
    signer-core
)

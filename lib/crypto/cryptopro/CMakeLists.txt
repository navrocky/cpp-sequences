set(TARGET signer-crypto-cryptopro)

find_package(Qt5 REQUIRED COMPONENTS Core)
find_package(CAPILite REQUIRED)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DUNIX -DHAVE_LIMITS_H -D_COMPACT -DHAVE_STDINT_H -DSIZEOF_VOID_P=8 -DIGNORE_LEGACY_FORMAT_MESSAGE_MSG")

include_directories(${CAPILite_INCLUDE_DIR})

set(SOURCES
    impl/cert_info_fetcher.cpp
    impl/cert_info_fetcher.h
    impl/cms_signer.cpp
    impl/cms_signer.h
    impl/config.cpp
    impl/config.h
    impl/crypto_context.h
    impl/crypto_context_provider.cpp
    impl/crypto_context_provider.h
    impl/definitions.h
    impl/digest.cpp
    impl/digest.h
    impl/key_containers.cpp
    impl/key_containers.h
    impl/key_containers_enumerator.cpp
    impl/key_containers_enumerator.h
    impl/key_containers_file_store.cpp
    impl/key_containers_file_store.h
    impl/mutex.cpp
    impl/mutex.h
    impl/name_file.cpp
    impl/name_file.h
    impl/pin_blocker.cpp
    impl/pin_blocker.h
    impl/removable_key_containers.cpp
    impl/removable_key_containers.h
    impl/signer.cpp
    impl/signer.h
    impl/tools.cpp
    impl/tools.h
    provider.cpp
    provider.h
)

set(DEPS
    Qt5::Core
    signer-core
    signer-crypto
    telemetry-core
    ${CAPILite_LIBRARIES}
)

if(USE_CRYPTOPRO_DSS)
    set(SOURCES ${SOURCES}
        impl/cp_dss.cpp
        impl/cp_dss.h
        impl/dss_slave_client.cpp
        impl/dss_slave_client.h
    )
endif()

if(USE_OPENTELEMETRY)
    set(DEPS ${DEPS} telemetry-opentelemetry)
else()
    set(DEPS ${DEPS} telemetry-stub)
endif()

add_library(${TARGET} ${SOURCES})

target_link_libraries(${TARGET} ${DEPS})

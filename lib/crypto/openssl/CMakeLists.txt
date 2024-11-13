set(TARGET signer-crypto-openssl)

find_package(Qt5 REQUIRED COMPONENTS Core)
find_package(OpenSSL REQUIRED COMPONENTS)

#set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DUNIX -DHAVE_LIMITS_H -D_COMPACT -DHAVE_STDINT_H -DSIZEOF_VOID_P=8 -DIGNORE_LEGACY_FORMAT_MESSAGE_MSG")

set(SOURCES
    impl/cert_info_fetcher.cpp
    impl/cert_info_fetcher.h
    impl/cms_signer.cpp
    impl/cms_signer.h
    impl/config.cpp
    impl/config.h
    impl/definitions.h
    impl/digest.cpp
    impl/digest.h
    impl/key_containers.cpp
    impl/key_containers.h
    impl/openssl_exception.cpp
    impl/openssl_exception.h
    impl/private_key.cpp
    impl/private_key.h
    impl/public_key.cpp
    impl/public_key.h
    impl/removable_key_containers.cpp
    impl/removable_key_containers.h
    impl/signer.cpp
    impl/signer.h
    impl/tools.cpp
    impl/tools.h
    impl/x509_cert_repository.cpp
    impl/x509_cert_repository.h
    impl/x509_certificate.cpp
    impl/x509_certificate.h
    provider.cpp
    provider.h
)

add_library(${TARGET} ${SOURCES})

target_link_libraries(${TARGET}
    Qt5::Core
    OpenSSL::Crypto
    signer-core
    signer-crypto
)

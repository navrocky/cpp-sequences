set(TARGET signer-crypto-openssl)

find_package(Qt5 REQUIRED COMPONENTS Core)
find_package(OpenSSL REQUIRED COMPONENTS)

#set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DUNIX -DHAVE_LIMITS_H -D_COMPACT -DHAVE_STDINT_H -DSIZEOF_VOID_P=8 -DIGNORE_LEGACY_FORMAT_MESSAGE_MSG")

set(SOURCES
    provider.h
    provider.cpp
    impl/config.h
    impl/config.cpp
    impl/digest.h
    impl/digest.cpp
    impl/signer.h
    impl/signer.cpp
    impl/cms_signer.h
    impl/cms_signer.cpp
    impl/openssl_exception.h
    impl/openssl_exception.cpp
    impl/x509_certificate.h
    impl/x509_certificate.cpp
    impl/private_key.h
    impl/private_key.cpp
    impl/public_key.h
    impl/public_key.cpp
    impl/tools.h
    impl/tools.cpp
    impl/cert_info_fetcher.h
    impl/cert_info_fetcher.cpp
    impl/key_containers.h
    impl/key_containers.cpp
    impl/x509_cert_repository.h
    impl/x509_cert_repository.cpp
)

add_library(${TARGET} ${SOURCES}
    impl/definitions.h)

target_link_libraries(${TARGET}
    Qt5::Core
    OpenSSL::Crypto
    signer-core
    signer-crypto
)

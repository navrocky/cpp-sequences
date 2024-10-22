set(TARGET signer-crypto-cryptopro)

find_package(Qt5 REQUIRED COMPONENTS Core)
find_package(CAPILite REQUIRED)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DUNIX -DHAVE_LIMITS_H -D_COMPACT -DHAVE_STDINT_H -DSIZEOF_VOID_P=8 -DIGNORE_LEGACY_FORMAT_MESSAGE_MSG")

include_directories(${CAPILite_INCLUDE_DIR})

set(SOURCES
    provider.h
    provider.cpp
    impl/digest.h
    impl/digest.cpp
    impl/signer.h
    impl/signer.cpp
    impl/cms_signer.h
    impl/cms_signer.cpp
    impl/cert_info_fetcher.h
    impl/cert_info_fetcher.cpp
    impl/tools.h
    impl/tools.cpp
    impl/config.h
    impl/config.cpp
    impl/key_containers.h
    impl/key_containers.cpp
    impl/key_containers_file_store.h
    impl/key_containers_file_store.cpp
    impl/name_file.h
    impl/name_file.cpp
    impl/pin_blocker.h
    impl/pin_blocker.cpp
    impl/mutex.h
    impl/mutex.cpp
    impl/definitions.h
    impl/key_containers_enumerator.h
    impl/key_containers_enumerator.cpp
)

add_library(${TARGET} ${SOURCES})

target_link_libraries(${TARGET}
    Qt5::Core
    signer-core
    signer-crypto
    ${CAPILite_LIBRARIES}
)

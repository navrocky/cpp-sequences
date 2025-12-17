set(TARGET signer-notarius)

set(SOURCES
    definitions.h
    service.cpp
    service.h
)

set(PROTO_FILES
    api.proto
)

set(DEPS
    Qt5::Core
    yaml-cpp
)

if(USE_PROTOBUF_OPENSUSE_TWEAKS)
    set(DEPS ${DEPS}
        absl_log_internal_message
        absl_log_internal_check_op
        absl_log_internal_nullguard
    )
endif()

include_directories(${CMAKE_RUN})

set(QT5_COMPONENTS Core)
find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})

find_package(Protobuf REQUIRED)

set(PROTO_DEST_DIR ${CMAKE_BINARY_DIR}/proto)

protobuf_generate_cpp(PROTO_SRCS PROTO_HDRS ${PROTO_DEST_DIR} ${PROTO_FILES})

add_library(${TARGET} STATIC ${PROTO_SRCS} ${SOURCES})
target_link_libraries(${TARGET}
    PUBLIC
        protobuf::libprotobuf
        ${DEPS}
)
target_include_directories(${TARGET} PUBLIC ${CMAKE_BINARY_DIR})

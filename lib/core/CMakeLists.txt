set(TARGET signer-core)

set(QT5_COMPONENTS Core Network)

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})

#set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror=suggest-override")

set(CMAKE_AUTOMOC ON)

set(SOURCES
    app_reloader.cpp
    app_reloader.h
    async_lazy.h
    base64_tools.cpp
    base64_tools.h
    class_logger.h
    command_line_options.cpp
    command_line_options.h
    config.cpp
    config.h
    config_change_detector.cpp
    config_change_detector.h
    content_type.cpp
    content_type.h
    context.cpp
    context.h
    definitions.h
    env_config_value_provider.cpp
    env_config_value_provider.h
    exception.cpp
    exception.h
    finalize.h
    http_client_tools.cpp
    http_client_tools.h
    http_tools.cpp
    http_tools.h
    id_generator.cpp
    id_generator.h
    implicit_shareable.h
    json_tools.cpp
    json_tools.h
    logger.cpp
    logger.h
    not_null.h
    options.cpp
    options.h
    paging.cpp
    paging.h
    parser_stream.cpp
    parser_stream.h
    pointers.h
    promise.h
    qstring_tools.cpp
    qstring_tools.h
    qvariant_walker.cpp
    qvariant_walker.h
    required_ptr.h
    result.h
    size_limited_cache.h
    std_tools.cpp
    std_tools.h
    thread_cache.h
    types.h
    user.h
    variant_tools.cpp
    variant_tools.h
    yaml_tools.cpp
    yaml_tools.h
)

set(DEPS
    Qt5::Core
    Qt5::Network
    yaml-cpp
)

add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

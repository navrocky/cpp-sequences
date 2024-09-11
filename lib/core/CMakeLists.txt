set(TARGET signer-core)

set(QT5_COMPONENTS Core)

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})

#set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror=suggest-override")

set(CMAKE_AUTOMOC ON)

set(SOURCES
    pointers.h
    exception.h
    exception.cpp
    implicit_shareable.h
    finalize.h
    config.h
    config.cpp
    yaml_tools.h
    yaml_tools.cpp
    env_config_value_provider.h
    env_config_value_provider.cpp
    config_change_detector.h
    config_change_detector.cpp
    app_reloader.h
    app_reloader.cpp
    id_generator.h
    id_generator.cpp
    context.h
    types.h
    std_tools.h
    std_tools.cpp
    required_ptr.h
    user.h
    definitions.h
    json_tools.h
    json_tools.cpp
    options.h
    options.cpp
    size_limited_cache.h
    thread_cache.h
    http_tools.h
    http_tools.cpp
    variant_tools.h
    variant_tools.cpp
    command_line_options.h
    command_line_options.cpp
)

set(DEPS
    Qt5::Core
    yaml-cpp
)

add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

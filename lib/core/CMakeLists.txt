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
    http_tools.h
    http_tools.cpp
    qvariant_walker.h
    qvariant_walker.cpp
    class_logger.h
    result.h
    async_lazy.h
    promise.h
    not_null.h
)

set(DEPS
    Qt5::Core
    yaml-cpp
)

add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

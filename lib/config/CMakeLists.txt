set(TARGET signer-config)

set(QT5_COMPONENTS Core)

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})

set(CMAKE_AUTOMOC ON)

set(SOURCES
    command_line_config_provider.cpp
    command_line_config_provider.h
    config_node.cpp
    config_node.h
    config_node_exception.cpp
    config_node_exception.h
    config_provider.cpp
    config_provider.h
    config_value_provider.cpp
    config_value_provider.h
    definitions.h
    env_config_provider.cpp
    env_config_provider.h
    env_config_value_provider.cpp
    env_config_value_provider.h
    path.cpp
    path.h
    qvariant_config_provider.cpp
    qvariant_config_provider.h
    tools.cpp
    tools.h
)

set(DEPS
    Qt5::Core
    yaml-cpp
)

add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

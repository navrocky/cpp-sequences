set(TARGET signer-core)

set(QT5_COMPONENTS Core)

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})

#set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror=suggest-override")

set(CMAKE_AUTOMOC ON)

set(SOURCES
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
)

set(DEPS
    Qt5::Core
    yaml-cpp
)

add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

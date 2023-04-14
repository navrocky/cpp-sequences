set(TARGET signer-logger)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror=suggest-override")

find_package(Qt5 REQUIRED COMPONENTS Core)

set(SOURCES
    definitions.h
    handler.h
    handler.cpp
    log_level.h
    log_level.cpp
    appender.h
    console_appender.h
    console_appender.cpp
    file_appender.h
    file_appender.cpp
    message.h
    message_formatter.h
    default_message_formatter.h
    default_message_formatter.cpp
    thread_map.h
    thread_map.cpp
)

set(DEPS
    Qt5::Core
    signer-core
)

if(USE_CURSES)
    find_package(Curses REQUIRED COMPONENTS)
    include_directories(${CURSES_INCLUDE_DIRS})
    set(DEPS ${DEPS} ${CURSES_LIBRARIES})
    add_definitions(-DUSE_CURSES)
endif()

add_library(${TARGET} ${SOURCES})

target_link_libraries(${TARGET} ${DEPS})

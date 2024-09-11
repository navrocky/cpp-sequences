cmake_minimum_required(VERSION 3.7)

cmake_policy(SET CMP0048 NEW)

project(signer LANGUAGES CXX)

include(cmake/git.cmake)
get_git_info("GIT_REVISION" "GIT_COMMIT_NUMBER")

# read version
file(READ "version" VERSION_FILE_CONTENT)
string(REGEX REPLACE "^.+SIGNER_VERSION=([0-9.]+).*$" "\\1" APP_VERSION ${VERSION_FILE_CONTENT})
message(STATUS "Signer version: " ${APP_VERSION})

configure_file(config.h.in config.h)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Werror=return-type")

set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CMAKE_SOURCE_DIR}/cmake")

include_directories(${CMAKE_CURRENT_SOURCE_DIR})

option(USE_OPENSSL "Compile with OpenSSL" FALSE)
option(USE_CRYPTOPRO "Compile with CryptoPro CSP" FALSE)
option(USE_OPENTELEMETRY "Compile with open telemetry" FALSE)
option(USE_CURSES "Compile with Ncurses support" FALSE)
option(USE_DEBUG_TOOLS "Compile with debug tools for integration testing" FALSE)
option(USE_SQL_STORAGE "Compile with SQL storages support" FALSE)
option(USE_REDIS_STORAGE "Compile with Redis like storages support" FALSE)
option(ENABLE_COVERAGE "Enable coverage" FALSE)

if(USE_OPENTELEMETRY)
    add_definitions(-DUSE_OPENTELEMETRY)
endif()

if(USE_DEBUG_TOOLS)
    add_definitions(-DUSE_DEBUG_TOOLS)
endif()

if(USE_SQL_STORAGE)
    add_definitions(-DUSE_SQL_STORAGE)
endif()

if(USE_REDIS_STORAGE)
    add_definitions(-DUSE_REDIS_STORAGE)
endif()

# enable code coverage
find_package(codecov)

add_subdirectory(app)
add_subdirectory(lib)
add_subdirectory(test)
add_subdirectory(integration_test)

coverage_evaluate()

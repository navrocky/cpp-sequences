set(YAML_CPP_BUILD_TESTS OFF CACHE BOOL "")
set(YAML_CPP_BUILD_CONTRIB OFF CACHE BOOL "")
set(YAML_CPP_BUILD_TOOLS OFF CACHE BOOL "")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-effc++ -Wno-shadow")
set(QUAZIP_QT_MAJOR_VERSION 5)
set(QUAZIP_INSTALL OFF CACHE BOOL "")
set(WITH_INSTALLER OFF CACHE BOOL "")

add_subdirectory(yaml-cpp)
add_subdirectory(http-server)
add_subdirectory(qtpromise)

set(WITH_INSTALLER OFF)
add_subdirectory(libmstch)

set(BUILD_SHARED_LIBS OFF)
add_subdirectory(quazip)

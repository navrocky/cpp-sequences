set(YAML_CPP_BUILD_TESTS OFF CACHE BOOL "")
set(YAML_CPP_BUILD_CONTRIB OFF CACHE BOOL "")
set(YAML_CPP_BUILD_TOOLS OFF CACHE BOOL "")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-effc++ -Wno-shadow")

add_subdirectory(yaml-cpp)
add_subdirectory(http-server)
add_subdirectory(qtpromise)

set(BUILD_SHARED_LIBS OFF)
add_subdirectory(quazip)

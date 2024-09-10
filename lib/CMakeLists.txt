add_subdirectory(3rdparty)

set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror=suggest-override")

add_subdirectory(core)
add_subdirectory(db)
add_subdirectory(auth)
add_subdirectory(openid)
add_subdirectory(crypto)
add_subdirectory(xml)
add_subdirectory(telemetry)
add_subdirectory(logger)
add_subdirectory(key_containers)

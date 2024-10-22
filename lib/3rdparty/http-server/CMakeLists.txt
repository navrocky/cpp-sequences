set(TARGET http-server)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-deprecated-declarations")

find_package(Qt5 REQUIRED COMPONENTS Core Network)

include_directories(${CMAKE_SOURCE_DIR}/lib/3rdparty/qtpromise/include)

set(CMAKE_AUTOMOC ON)

set(SOURCES
    forward.h
    const.h
    httpConnection.cpp
    httpConnection.h
    httpCookie.h
    httpData.cpp
    httpData.h
    httpRequest.cpp
    httpRequest.h
    httpRequestHandler.h
    httpRequestRouter.cpp
    httpRequestRouter.h
    httpResponse.cpp
    httpResponse.h
    httpServerConfig.h
    httpServer.cpp
    httpServer.h
    middleware.h
    util.cpp
    util.h
    middleware/CORS.cpp
    middleware/auth.cpp
    middleware/getArray.cpp
    middleware/getObject.cpp
    middleware/verifyJson.cpp
)

add_library(${TARGET} ${SOURCES})

target_link_libraries(${TARGET}
    Qt5::Core
    Qt5::Network
    qtpromise
    z
)

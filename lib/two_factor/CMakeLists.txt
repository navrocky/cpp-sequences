set(TARGET signer-two-factor)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror=suggest-override")

find_package(Qt5 REQUIRED COMPONENTS Core)

set(SOURCES
  definitions.h
  service.cpp
  service.h
)

add_library(${TARGET} ${SOURCES})

target_link_libraries(${TARGET}
    Qt5::Core
    signer-core
    signer-two-factor-kontur
)

add_subdirectory(kontur)

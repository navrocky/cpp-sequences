set(TARGET signer)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 REQUIRED COMPONENTS Core LinguistTools)

set(TS_FILES signer_ru_RU.ts)

add_executable(${TARGET}
  main.cpp
  ${TS_FILES}
)
target_link_libraries(${TARGET} Qt5::Core signer-xml)

qt5_create_translation(QM_FILES ${CMAKE_SOURCE_DIR} ${TS_FILES})

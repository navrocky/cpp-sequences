set(TARGET signer-auth)

set(QT5_COMPONENTS Core)

find_package(Qt5 REQUIRED COMPONENTS ${QT5_COMPONENTS})

set(SOURCES
    roles.h
    roles.cpp
    permissions_service.h
    permissions_service.cpp
    config_roles_repository.h
    config_roles_repository.cpp
    users.h
    users.cpp
    definitions.h
    config_users_repository.h
    config_users_repository.cpp
    std_permissions.h
    std_permissions.cpp
)

set(DEPS
    Qt5::Core
    yaml-cpp
)

add_library(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} ${DEPS})

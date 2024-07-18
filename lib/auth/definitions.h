#pragma once

#include <memory>

namespace Auth {

class RolesRepository;
using RolesRepositoryPtr = std::shared_ptr<RolesRepository>;

class PermissionsService;
using PermissionsServicePtr = std::shared_ptr<PermissionsService>;

class UsersRepository;
using UsersRepositoryPtr = std::shared_ptr<UsersRepository>;

class PermissionsService;
using PermissionsServicePtr = std::shared_ptr<PermissionsService>;

}

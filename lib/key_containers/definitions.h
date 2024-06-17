#pragma once

#include <memory>

namespace KeyContainers {

class KeyContainersRepository;
using KeyContainersRepositoryPtr = std::shared_ptr<KeyContainersRepository>;

class KeyContainerFilesRepository;
using KeyContainerFilesRepositoryPtr = std::shared_ptr<KeyContainerFilesRepository>;

class KeyContainersService;
using KeyContainersServicePtr = std::shared_ptr<KeyContainersService>;

class UsersInfoRepository;
using UsersInfoRepositoryPtr = std::shared_ptr<UsersInfoRepository>;

class KeyContainerFilesValidator;
using KeyContainerFilesValidatorPtr = std::shared_ptr<KeyContainerFilesValidator>;

}

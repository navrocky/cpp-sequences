#pragma once

#include <functional>
#include <memory>

#include <lib/auth/permissions_service.h>
#include <lib/core/exception.h>
#include <lib/core/id_generator.h>
#include <lib/core/optional.hpp>
#include <lib/db/mem/connection.h>
#include <lib/key_containers/key_containers.h>
#include <lib/key_containers/mem_key_container_files_repository.h>
#include <lib/key_containers/mem_key_containers_repository.h>
#include <lib/key_containers/mem_users_info_repository.h>

#include "mocked_crypto.h"
#include "mocked_key_container_files_validator.h"
#include "mocked_roles_repository.h"

template <typename T>
using Factory = std::function<T()>;

template <typename T>
Factory<T> lazy(const Factory<T>& f)
{
    struct Context {
        Factory<T> f;
        nonstd::optional<T> v;
    };
    auto ctx = std::make_shared<Context>(Context { .f = f });
    return [ctx]() {
        if (!ctx->v.has_value()) {
            ctx->v = ctx->f();
        }
        return *ctx->v;
    };
}

#define LAZY_FACTORY(Type, FieldName) Factory<Type> FieldName = lazy<Type>

class TestModule {
public:
    LAZY_FACTORY(Core::IdGeneratorPtr, idGenerator)([]() { return std::make_shared<Core::UuidIdGenerator>(); });

    LAZY_FACTORY(DB::ConnectionPtr, dbConnection)([]() { return std::make_shared<DB::Mem::Connection>(); });

    LAZY_FACTORY(Auth::RolesRepositoryPtr, rolesRepository)
    ([]() { return std::make_shared<MockedRolesRepository>(std::vector<Auth::Role> {}); });

    LAZY_FACTORY(Auth::PermissionsServicePtr, permissionsService)
    ([this]() {
        return std::make_shared<Auth::PermissionsService>(
            Auth::PermissionsService::Opts { .rolesRepository = rolesRepository() });
    });

    LAZY_FACTORY(KeyContainers::KeyContainersRepositoryPtr, keyContainersRepository)
    ([&]() { return std::make_shared<KeyContainers::MemKeyContainersRepository>(usersInfoRepository()); });

    LAZY_FACTORY(KeyContainers::KeyContainerFilesRepositoryPtr, keyContainerFilesRepository)
    ([]() { return std::make_shared<KeyContainers::MemKeyContainerFilesRepository>(); });

    LAZY_FACTORY(KeyContainers::UsersInfoRepositoryPtr, usersInfoRepository)
    ([]() { return std::make_shared<KeyContainers::MemUsersInfoRepository>(); });

    LAZY_FACTORY(Crypto::ProviderPtr, cryptoProvider)
    ([]() { return Crypto::ProviderPtr(std::make_shared<MockedCryptoProvider>()); });

    LAZY_FACTORY(KeyContainers::KeyContainerFilesValidatorPtr, keyContainerFilesValidator)
    ([]() {
        return KeyContainers::KeyContainerFilesValidatorPtr(std::make_shared<MockedKeyContainerFilesValidator>());
    });

    LAZY_FACTORY(KeyContainers::KeyContainersServicePtr, keyContainersService)
    ([this]() {
        return std::make_shared<KeyContainers::KeyContainersService>(KeyContainers::KeyContainersService::Opts {
            .dbConnection = dbConnection(),
            .idGenerator = idGenerator(),
            .repository = keyContainersRepository(),
            .filesRepository = keyContainerFilesRepository(),
            .usersInfoRepository = usersInfoRepository(),
            .permissionsService = permissionsService(),
            .containerFilesValidator = keyContainerFilesValidator(),
        });
    });
};

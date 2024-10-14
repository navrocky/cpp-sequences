#pragma once

#include <functional>
#include <memory>
#include <optional>

#include <lib/auth/permissions_service.h>
#include <lib/core/exception.h>
#include <lib/core/id_generator.h>
#include <lib/cp_dss/mem/cert_meta_repository.h>
#include <lib/db/mem/connection.h>
#include <lib/key_containers/key_containers.h>
#include <lib/key_containers/mem/key_container_files_repository.h>
#include <lib/key_containers/mem/key_containers_repository.h>
#include <lib/key_containers/mem/users_info_repository.h>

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
        std::optional<T> v;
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
    LAZY_FACTORY(Core::IdGeneratorNNPtr, idGenerator)([]() { return makeShared<Core::UuidIdGenerator>(); });

    LAZY_FACTORY(DB::ConnectionNNPtr, dbConnection)([]() { return makeShared<DB::Mem::Connection>(); });

    LAZY_FACTORY(Auth::RolesRepositoryNNPtr, rolesRepository)
    ([]() { return makeShared<MockedRolesRepository>(std::vector<Auth::Role> {}); });

    LAZY_FACTORY(Auth::PermissionsServiceNNPtr, permissionsService)
    ([this]() {
        return makeShared<Auth::PermissionsService>(
            Auth::PermissionsService::Opts { .rolesRepository = rolesRepository() });
    });

    LAZY_FACTORY(KeyContainers::KeyContainersRepositoryNNPtr, keyContainersRepository)
    ([&]() {
        return makeShared<KeyContainers::Mem::KeyContainersRepository>(
            usersInfoRepository().as_nullable(), keyContainerFilesRepository().as_nullable());
    });

    LAZY_FACTORY(KeyContainers::KeyContainerFilesRepositoryNNPtr, keyContainerFilesRepository)
    ([]() { return makeShared<KeyContainers::Mem::KeyContainerFilesRepository>(); });

    LAZY_FACTORY(KeyContainers::UsersInfoRepositoryNNPtr, usersInfoRepository)
    ([]() { return makeShared<KeyContainers::Mem::UsersInfoRepository>(); });

    LAZY_FACTORY(Crypto::ProviderPtr, cryptoProvider)
    ([]() { return Crypto::ProviderPtr(std::make_shared<MockedCryptoProvider>()); });

    LAZY_FACTORY(KeyContainers::CryptoProviderNNPtr, keyContainerFilesValidator)
    ([]() { return KeyContainers::CryptoProviderNNPtr(makeShared<MockedKeyContainersCryptoProvider>()); });

    LAZY_FACTORY(Audit::LogNNPtr, auditLog)
    ([this]() {
        return makeShared<Audit::Log>(Audit::Log::Opts {
            .idGenerator = idGenerator(),
            .backends = {},
        });
    });

    LAZY_FACTORY(KeyContainers::KeyContainersServiceNNPtr, keyContainersService)
    ([this]() {
        return makeShared<KeyContainers::KeyContainersService>(KeyContainers::KeyContainersService::Opts {
            .dbConnection = dbConnection(),
            .idGenerator = idGenerator(),
            .repository = keyContainersRepository(),
            .filesRepository = keyContainerFilesRepository(),
            .usersInfoRepository = usersInfoRepository(),
            .permissionsService = permissionsService(),
            .containerFilesValidator = keyContainerFilesValidator(),
        });
    });

    LAZY_FACTORY(CpDss::CertMetaRepositoryNNPtr, certMetaRepository)
    ([]() { return makeShared<CpDss::Mem::CertMetaRepository>(); });
};

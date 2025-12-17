#pragma once

#include <functional>
#include <memory>
#include <optional>

#include <QNetworkAccessManager>

#include <lib/app/services/definitions.h>
#include <lib/auth/permissions_service.h>
#include <lib/core/exception.h>
#include <lib/core/id_generator.h>
#include <lib/db/mem/connection.h>
#include <lib/key_containers/key_containers.h>
#include <lib/key_containers/mem/key_container_files_repository.h>
#include <lib/key_containers/mem/key_containers_repository.h>
#include <lib/key_containers/mem/users_info_repository.h>
#ifdef USE_OPENTELEMETRY
#include <lib/telemetry/opentelemetry/metrics/provider.h>
#else
#include <lib/telemetry/stub/metrics/provider.h>
#endif

#ifdef USE_CRYPTOPRO_DSS
#include <lib/cp_dss/mem/cert_meta_repository.h>
#endif

#include "mocked_crypto.h"
#include "mocked_key_container_files_validator.h"
#include "mocked_roles_repository.h"
#include "mocked_sign_metrics_service.h"
#include "mocked_two_factor_service.h"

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
    LAZY_FACTORY(Core::IdGeneratorNNPtr, idGenerator)([]() { return makeNNShared<Core::UuidIdGenerator>(); });

    LAZY_FACTORY(DB::ConnectionNNPtr, dbConnection)([]() { return makeNNShared<DB::Mem::Connection>(); });

    LAZY_FACTORY(Telemetry::Metrics::ProviderNNPtr, metricsProvider)([]() {
#ifdef USE_OPENTELEMETRY
        return makeNNShared<OpenTelemetry::Metrics::Provider>("test", "1.0");
#else
        return makeNNShared<Telemetry::Stub::Metrics::Provider>();
#endif
    });

    LAZY_FACTORY(Auth::RolesRepositoryNNPtr, rolesRepository)
    ([] { return makeNNShared<MockedRolesRepository>(std::vector<Auth::Role> {}); });

    LAZY_FACTORY(Auth::PermissionsServiceNNPtr, permissionsService)
    ([this] {
        return makeNNShared<Auth::PermissionsService>(
            Auth::PermissionsService::Opts { .rolesRepository = rolesRepository() });
    });

    LAZY_FACTORY(KeyContainers::KeyContainersRepositoryNNPtr, keyContainersRepository)
    ([&] {
        return makeNNShared<KeyContainers::Mem::KeyContainersRepository>(
            usersInfoRepository().as_nullable(), keyContainerFilesRepository().as_nullable());
    });

    LAZY_FACTORY(KeyContainers::KeyContainerFilesRepositoryNNPtr, keyContainerFilesRepository)
    ([] { return makeNNShared<KeyContainers::Mem::KeyContainerFilesRepository>(); });

    LAZY_FACTORY(KeyContainers::UsersInfoRepositoryNNPtr, usersInfoRepository)
    ([] { return makeNNShared<KeyContainers::Mem::UsersInfoRepository>(); });

    LAZY_FACTORY(Crypto::ProviderNNPtr, cryptoProvider)
    ([] { return makeNNShared<MockedCryptoProvider>(); });

    LAZY_FACTORY(KeyContainers::CryptoProviderNNPtr, keyContainerFilesValidator)
    ([] { return KeyContainers::CryptoProviderNNPtr(makeNNShared<MockedKeyContainersCryptoProvider>()); });

    LAZY_FACTORY(Audit::LogNNPtr, auditLog)
    ([this] {
        return makeNNShared<Audit::Log>(Audit::Log::Opts {
            .idGenerator = idGenerator(),
            .backends = {},
        });
    });

    LAZY_FACTORY(KeyContainers::KeyContainersServiceNNPtr, keyContainersService)
    ([this] {
        return makeNNShared<KeyContainers::KeyContainersService>(KeyContainers::KeyContainersService::Opts {
            .dbConnection = dbConnection(),
            .idGenerator = idGenerator(),
            .repository = keyContainersRepository(),
            .filesRepository = keyContainerFilesRepository(),
            .usersInfoRepository = usersInfoRepository(),
            .permissionsService = permissionsService(),
            .containerFilesValidator = keyContainerFilesValidator(),
        });
    });

    LAZY_FACTORY(NotNullPtr<QNetworkAccessManager>, networkAccessManager)
    ([] { return makeNNShared<QNetworkAccessManager>(); });

    LAZY_FACTORY(TwoFactor::ServiceNNPtr, twoFactorService)([] { return makeNNShared<MockedTwoFactorService>(); });

    LAZY_FACTORY(App::Services::SignMetricsServiceNNPtr, signMetricService)(
        [] { return makeNNShared<MockedSignMetricsService>(); });

#ifdef USE_CRYPTOPRO_DSS
    LAZY_FACTORY(CpDss::CertMetaRepositoryNNPtr, certMetaRepository)(
        []() { return makeNNShared<CpDss::Mem::CertMetaRepository>(); });
#endif
};

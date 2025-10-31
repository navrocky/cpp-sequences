// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <lib/app/common/crypto_key_container_adapter.h>
#include <lib/crypto/cert_info_fetcher.h>
#include <lib/crypto/cryptopro/provider.h>
#include <lib/db/connection.h>
#include <lib/key_containers/redis/key_container_files_repository.h>
#include <lib/key_containers/redis/key_containers_repository.h>
#include <lib/key_containers/redis/users_info_repository.h>
// #include <lib/logger/console_appender.h>
// #include <lib/logger/default_message_formatter.h>
// #include <lib/logger/handler.h>
#include <test/mocks/mocked_roles_repository.h>
#include <test/tools.h>

#include "../mocks/test_module.h"

#if defined(USE_CRYPTOPRO) && defined(USE_REDIS_STORAGE)

Config::ConfigNode createConfig()
{
    QMap<QString, QVariant> config;
    config["keyStore"] = "HDIMAGE";
    QList<QVariant> keys;
    config["keys"] = keys;
    return createConfigNode(config);
}

TEST_CASE("SIGNER-431: CP and Redis get cert info", "[integration]")
{
    // Log::Handler logHandler;
    // logHandler.setLogLevel(QtMsgType::QtDebugMsg);
    // auto logFormatter = makeShared<Log::DefaultMessageFormatter>();
    // logHandler.addAppender(makeShared<Log::ConsoleAppender>(logFormatter));

    TestModule m;

    auto connection = cpp::assume_not_null(createTestRedisConnection());
    auto usersInfoRepo = makeNNShared<KeyContainers::Redis::UsersInfoRepository>();
    auto filesRepo = makeNNShared<KeyContainers::Redis::KeyContainerFilesRepository>();
    auto contRepo = makeNNShared<KeyContainers::Redis::KeyContainersRepository>(
        usersInfoRepo.as_nullable(), filesRepo.as_nullable());

    auto cryptoKeyContainerAdapter
        = makeNNShared<App::Common::CryptoKeyContainerAdapter>(App::Common::CryptoKeyContainerAdapter::Opts {
            .dbConnection = connection,
            .kcFilesRepo = filesRepo,
            .auditLog = m.auditLog(),
        });

    auto provider = makeNNShared<Crypto::CryptoPro::Provider>(
        Crypto::ProviderOpts {
            .config = createConfig(),
            .keyContainerProvider = cryptoKeyContainerAdapter,
        },
        Crypto::CryptoPro::Provider::Opts {
            .networkAccessManager = m.networkAccessManager(),
            .metricsProvider = m.metricsProvider(),
        });

    auto rolesRepo = makeNNShared<MockedRolesRepository>(std::vector<Auth::Role> { Auth::Role {
        .name = "user",
        .permissions = { Auth::Permission::fromStringDefinition("CONTAINERS_READ:OWN_GROUP") },
    } });

    auto permissionService = makeNNShared<Auth::PermissionsService>(Auth::PermissionsService::Opts {
        .rolesRepository = rolesRepo,
    });

    auto kcService = makeShared<KeyContainers::KeyContainersService>(KeyContainers::KeyContainersService::Opts {
        .dbConnection = connection,
        .idGenerator = m.idGenerator(),
        .repository = contRepo,
        .filesRepository = filesRepo,
        .usersInfoRepository = usersInfoRepo,
        .permissionsService = permissionService,
        .containerFilesValidator = cryptoKeyContainerAdapter,
    });

    cryptoKeyContainerAdapter->setCryptoProvider(provider.as_nullable());
    cryptoKeyContainerAdapter->setKcService(kcService);

    auto ctx = makeShared<Context>();

    auto userId = "user1";
    auto key1Id = "key1";
    auto key2Id = "key2";
    auto key1Group = "keyGroup1";
    auto key2Group = "keyGroup2";

    DB::runWithRWTransaction(connection, [&](auto tx) {
        usersInfoRepo->save(ctx, tx,
            {
                .id = userId,
                .groups = { key1Group, key2Group },
            });

        contRepo->save(ctx, tx,
            {
                .id = key1Id,
                .type = KeyContainers::KeyType::PERSISTENT,
                .pin = "123456",
                .userInfoId = userId,
                .group = key1Group,
            });

        contRepo->save(ctx, tx,
            {
                .id = key2Id,
                .type = KeyContainers::KeyType::PERSISTENT,
                .pin = "123456",
                .userInfoId = userId,
                .group = key2Group,
            });

        auto saveFile = [&](const QString& keyId, const QString& dirName, const QString& fileName) {
            auto fn = fileName;
            fn.replace("/", "_");
            fn.replace(".", "_");
            KeyContainers::KeyContainerFile f = {
                .id = QString("%1_%2").arg(keyId, fn),
                .name = fileName,
                .keyContainerId = keyId,
                .body = readResource(QString("%1/%2").arg(dirName, fileName)),
            };
            filesRepo->save(ctx, tx, f);
        };

        auto saveKeyFiles = [&](const QString& keyId, const QString& dirName) {
            saveFile(keyId, dirName, "header.key");
            saveFile(keyId, dirName, "masks.key");
            saveFile(keyId, dirName, "masks2.key");
            saveFile(keyId, dirName, "name.key");
            saveFile(keyId, dirName, "primary.key");
            saveFile(keyId, dirName, "primary2.key");
        };

        saveKeyFiles(key1Id, "../../scripts/keys/testrgos.000");
        saveKeyFiles(key2Id, "../../scripts/keys/testrgos.001");
    });

    auto userCtx = makeShared<Context>();
    userCtx->requestId = Core::RequestId("1");
    userCtx->userInfo = User {
        .id = userId,
        .groups = { key1Group, key2Group },
        .roles = { "user" },
    };

    SECTION("Get cert of key1")
    {
        auto info = provider->getCertInfoFetcher()->get(userCtx, key1Id);
        REQUIRE(info.subject.toStdString() == "CN=Test GOST 12 256");
    }
    SECTION("Get cert of key2")
    {
        auto info = provider->getCertInfoFetcher()->get(userCtx, key2Id);
        REQUIRE(info.subject.toStdString() == "CN=Test GOST 12 512");
    }
}

#endif

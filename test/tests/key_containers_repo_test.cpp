// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <QDebug>
#include <QStringList>

#ifdef USE_REDIS_STORAGE
#include <lib/key_containers/redis/key_container_files_repository.h>
#include <lib/key_containers/redis/key_containers_repository.h>
#include <lib/key_containers/redis/users_info_repository.h>
#endif
#ifdef USE_SQL_STORAGE
#include <lib/key_containers/sql/key_containers_repository.h>
#include <lib/key_containers/sql/users_info_repository.h>
#endif
#include <lib/db/mem/connection.h>
#include <lib/key_containers/mem/key_containers_repository.h>
#include <lib/key_containers/mem/users_info_repository.h>

#include "../mocks/mocked_entities.h"
#include "../mocks/test_module.h"
#include "../tools.h"

using namespace KeyContainers;

namespace {

struct Configuration {
    DB::ConnectionPtr connection;
    UsersInfoRepositoryPtr usersInfoRepo;
    KeyContainersRepositoryPtr contRepo;
};

#ifdef USE_REDIS_STORAGE
struct RedisConfiguration : public Configuration {
    RedisConfiguration()
    {
        connection = createTestRedisConnection();
        usersInfoRepo = std::make_shared<Redis::UsersInfoRepository>();
        auto filesRepo = std::make_shared<Redis::KeyContainerFilesRepository>();
        contRepo = std::make_shared<Redis::KeyContainersRepository>(usersInfoRepo, filesRepo);
    }
};
#endif

#ifdef USE_SQL_STORAGE
struct SqlConfiguration : public Configuration {
    SqlConfiguration()
    {
        connection = createTestSqlConnection();
        usersInfoRepo = std::make_shared<Sql::UsersInfoRepository>();
        contRepo = std::make_shared<Sql::KeyContainersRepository>();
    }
};
#endif

struct MemConfiguration : public Configuration {
    MemConfiguration()
    {
        TestModule m;
        connection = m.dbConnection().as_nullable();
        usersInfoRepo = m.usersInfoRepository().as_nullable();
        contRepo = m.keyContainersRepository().as_nullable();
    }
};

}

std::vector<KeyContainers::KeyContainer> sortKC(const std::vector<KeyContainers::KeyContainer>& kc)
{
    auto res = kc;
    std::sort(res.begin(), res.end(), [](const auto& kc1, const auto& kc2) { return kc1.id < kc2.id; });
    return res;
}

TEMPLATE_TEST_CASE("Key containers repository", "[key_containers_repository]",
#ifdef USE_REDIS_STORAGE
    RedisConfiguration,
#endif
#ifdef USE_SQL_STORAGE
    SqlConfiguration,
#endif
    MemConfiguration)
{
    TestType c;

    auto u1 = mockUserInfo();
    u1.id = "user1";
    u1.externalId = "123";

    auto u2 = mockUserInfo();
    u2.id = "user2";
    u2.externalId = "124";

    auto kc1 = mockKeyContainer();
    kc1.id = "1";
    kc1.userInfoId = u1.id;

    auto kc2 = mockKeyContainer();
    kc2.id = "2";
    kc2.userInfoId = u2.id;
    kc2.name = "esia2_name";
    kc2.alias = "esia2";
    kc2.group = "org2";
    kc2.twoFactorMode = TwoFactor::UsageMode::ENABLED;

    auto kc3 = mockKeyContainer();
    kc3.id = "3";
    kc3.userInfoId = u2.id;
    kc3.name = "esia3";
    kc3.alias = "esia3";
    kc3.group = "org2";

    auto ctx = std::make_shared<Context>();

    SECTION("Save and find all")
    {
        DB::runWithRWTransaction(c.connection, [&](auto tx) {
            c.usersInfoRepo->save(ctx, tx, u1);
            c.usersInfoRepo->save(ctx, tx, u2);
            c.contRepo->save(ctx, tx, kc1);
            c.contRepo->save(ctx, tx, kc1);
            c.contRepo->save(ctx, tx, kc2);
            c.contRepo->save(ctx, tx, kc3);

            REQUIRE(sortKC(c.contRepo->findAll(ctx, tx)) == std::vector<KeyContainer> { kc1, kc2, kc3 });
            REQUIRE(c.contRepo->findAll(ctx, tx, KeyContainers::KeyContainersFilter { .name = "esia2_name" })
                == std::vector<KeyContainer> { kc2 });
            REQUIRE(c.contRepo->findAll(ctx, tx, KeyContainers::KeyContainersFilter { .alias = "esia" })
                == std::vector<KeyContainer> { kc1 });
            REQUIRE(c.contRepo->findAll(ctx, tx, KeyContainers::KeyContainersFilter { .ids = { kc1.id } })
                == std::vector<KeyContainer> { kc1 });
            REQUIRE(c.contRepo->findAll(ctx, tx, KeyContainers::KeyContainersFilter { .groups = { "org1" } })
                == std::vector<KeyContainer> { kc1 });
            REQUIRE(c.contRepo->findAll(ctx, tx, KeyContainers::KeyContainersFilter { .groups = { "org1", "org2" } })
                == std::vector<KeyContainer> { kc1, kc2, kc3 });
            REQUIRE(c.contRepo->findAll(ctx, tx, KeyContainers::KeyContainersFilter { .idOrNameOrAlias = "esia" })
                == std::vector<KeyContainer> { kc1 });
            REQUIRE(c.contRepo->findAll(
                        ctx, tx, KeyContainers::KeyContainersFilter { .idOrNameOrAlias = "esia key container" })
                == std::vector<KeyContainer> { kc1 });
            REQUIRE(c.contRepo->findAll(ctx, tx, KeyContainers::KeyContainersFilter { .idOrNameOrAlias = kc1.id })
                == std::vector<KeyContainer> { kc1 });
            REQUIRE(c.contRepo->findAll(ctx, tx, KeyContainers::KeyContainersFilter { .ownerExternalId = "124" })
                == std::vector<KeyContainer> { kc2, kc3 });

            REQUIRE(c.contRepo->findAll(ctx, tx, {}, { .limit = 1 }).size() == 1);
            REQUIRE(c.contRepo->findAll(ctx, tx, {}, { .from = 1 }).size() == 2);
            REQUIRE(c.contRepo->findAll(ctx, tx, {}, { .from = 1, .limit = 1 }).size() == 1);

            REQUIRE(c.contRepo->count(ctx, tx, {}) == 3);
            REQUIRE(c.contRepo->count(ctx, tx, KeyContainers::KeyContainersFilter { .ownerExternalId = "124" }) == 2);
        });
    }

    SECTION("Save and delete")
    {
        DB::runWithRWTransaction(c.connection, [&](auto tx) {
            c.usersInfoRepo->save(ctx, tx, u1);
            c.usersInfoRepo->save(ctx, tx, u2);
            c.contRepo->save(ctx, tx, kc1);
            c.contRepo->save(ctx, tx, kc2);

            c.contRepo->remove(ctx, tx, kc1.id);

            REQUIRE(c.contRepo->findAll(ctx, tx) == std::vector<KeyContainer> { kc2 });
        });
    }
}

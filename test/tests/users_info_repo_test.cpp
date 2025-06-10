// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <QDebug>
#include <QStringList>

#ifdef USE_SQL_STORAGE
#include <lib/key_containers/sql/users_info_repository.h>
#endif
#ifdef USE_REDIS_STORAGE
#include <lib/key_containers/redis/users_info_repository.h>
#endif

#include "../mocks/mocked_entities.h"
#include "../mocks/test_module.h"
#include "../tools.h"

using namespace KeyContainers;

namespace {

struct Configuration {
    DB::ConnectionPtr connection;
    UsersInfoRepositoryPtr repo;
};

#ifdef USE_REDIS_STORAGE
struct RedisConfiguration : public Configuration {
    RedisConfiguration()
    {
        connection = createTestRedisConnection();
        repo = std::make_shared<Redis::UsersInfoRepository>();
    }
};
#endif

#ifdef USE_SQL_STORAGE
struct SqlConfiguration : public Configuration {
    SqlConfiguration()
    {
        connection = createTestSqlConnection();
        repo = std::make_shared<Sql::UsersInfoRepository>();
    }
};
#endif

struct MemConfiguration : public Configuration {
    MemConfiguration()
    {
        TestModule m;
        connection = m.dbConnection().as_nullable();
        repo = m.usersInfoRepository().as_nullable();
    }
};

}

TEMPLATE_TEST_CASE("Users info repository", "[users_info_repo]",
#ifdef USE_REDIS_STORAGE
    RedisConfiguration,
#endif
#ifdef USE_SQL_STORAGE
    SqlConfiguration,
#endif
    MemConfiguration)
{
    TestType c;
    auto user = mockUserInfo();
    user.name = "jo:hn";

    auto ctx = std::make_shared<Context>();

    SECTION("Save and find one")
    {
        DB::runWithRWTransaction(c.connection, [&](auto tx) { c.repo->save(ctx, tx, user); });

        DB::runWithROTransaction(c.connection, [&](auto tx) {
            REQUIRE(c.repo->findOne(ctx, tx) == user);
            REQUIRE(c.repo->findOne(ctx, tx, KeyContainers::UsersInfoFilter { .ids = { "1", "2" } }) == user);
            REQUIRE(c.repo->findOne(ctx, tx, KeyContainers::UsersInfoFilter { .ids = { "1", "2" } }) == user);
            REQUIRE(c.repo->findOne(ctx, tx, KeyContainers::UsersInfoFilter { .ids = { "3" } }) == std::nullopt);
            REQUIRE(c.repo->findOne(ctx, tx, KeyContainers::UsersInfoFilter { .name = "jo:hn" }) == user);
            REQUIRE(c.repo->findOne(ctx, tx, KeyContainers::UsersInfoFilter { .email = "john@example.com" }) == user);
            REQUIRE(c.repo->findOne(ctx, tx, KeyContainers::UsersInfoFilter { .externalId = "123" }) == user);
            REQUIRE(c.repo->findOne(ctx, tx, KeyContainers::UsersInfoFilter { .externalId = "124" }) == std::nullopt);
        });
    }
    SECTION("Save twice")
    {
        DB::runWithRWTransaction(c.connection, [&](auto tx) {
            c.repo->save(ctx, tx, user);
            user.name = "Peter";
            c.repo->save(ctx, tx, user);
            auto loadedUser = c.repo->findOne(ctx, tx, KeyContainers::UsersInfoFilter { .name = "Peter" });
            REQUIRE(loadedUser == user);
        });
    }
}

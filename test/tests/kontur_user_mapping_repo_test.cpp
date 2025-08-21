// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#ifdef USE_REDIS_STORAGE
#include <lib/two_factor/kontur/redis/user_mapping_repository.h>
#endif
#ifdef USE_SQL_STORAGE
#include <lib/two_factor/kontur/sql/user_mapping_repository.h>
#endif
#include <lib/db/mem/connection.h>
#include <lib/two_factor/kontur/definitions.h>
#include <lib/two_factor/kontur/mem/user_mapping_repository.h>

#include "../mocks/test_module.h"
#include "../tools.h"

using namespace TwoFactor::Kontur;

namespace {

struct Configuration {
    DB::ConnectionPtr connection;
    UserMappingRepositoryPtr userMappingRepo;
};

#ifdef USE_REDIS_STORAGE
struct RedisConfiguration : public Configuration {
    RedisConfiguration()
    {
        connection = createTestRedisConnection();
        userMappingRepo = makeShared<Redis::UserMappingRepository>();
    }
};
#endif

#ifdef USE_SQL_STORAGE
struct SqlConfiguration : public Configuration {
    SqlConfiguration()
    {
        connection = createTestSqlConnection();
        userMappingRepo = makeShared<Sql::UserMappingRepository>();
    }
};
#endif

struct MemConfiguration : public Configuration {
    MemConfiguration()
    {
        TestModule m;
        connection = m.dbConnection().as_nullable();
        userMappingRepo = makeShared<Mem::UserMappingRepository>();
    }
};

}

TEMPLATE_TEST_CASE("Kontur 2FA: User mapping repository", "[kontur_2fa_user_mapping_repository]",
#ifdef USE_REDIS_STORAGE
    RedisConfiguration,
#endif
#ifdef USE_SQL_STORAGE
    SqlConfiguration,
#endif
    MemConfiguration)
{
    TestType c;

    auto ctx = std::make_shared<Context>();

    SECTION("Save and find")
    {
        DB::runWithRWTransaction(c.connection, [&](auto tx) {
            UserMappingRepositoryPtr repo = c.userMappingRepo;

            repo->saveKonturUserId(ctx, tx, "local1", "kontur1");
            REQUIRE(repo->findKonturUserId(ctx, tx, "local1").value_or("").toStdString() == "kontur1");
            REQUIRE(repo->findKonturUserId(ctx, tx, "wrong").value_or("").toStdString() == "");
        });
    }
}

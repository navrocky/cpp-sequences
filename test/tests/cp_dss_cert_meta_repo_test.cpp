// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <QDebug>
#include <QStringList>

#include <lib/cp_dss/mem/cert_meta_repository.h>
#ifdef USE_REDIS_STORAGE
#include <lib/cp_dss/redis/cert_meta_repository.h>
#endif
#ifdef USE_SQL_STORAGE
#include <lib/cp_dss/sql/cert_meta_repository.h>
#endif
#include <lib/db/mem/connection.h>

#include "../mocks/test_module.h"
#include "../tools.h"

using namespace CpDss;

namespace {

struct Configuration {
    DB::ConnectionPtr connection;
    CertMetaRepositoryPtr certMetaRepo;
};

#ifdef USE_REDIS_STORAGE
struct RedisConfiguration : public Configuration {
    RedisConfiguration()
    {
        connection = createTestRedisConnection();
        certMetaRepo = std::make_shared<Redis::CertMetaRepository>();
    }
};
#endif

#ifdef USE_SQL_STORAGE
struct SqlConfiguration : public Configuration {
    SqlConfiguration()
    {
        connection = createTestSqlConnection();
        certMetaRepo = std::make_shared<Sql::CertMetaRepository>();
    }
};
#endif

struct MemConfiguration : public Configuration {
    MemConfiguration()
    {
        TestModule m;
        connection = m.dbConnection().as_nullable();
        certMetaRepo = m.certMetaRepository().as_nullable();
    }
};

}

TEMPLATE_TEST_CASE("Cert meta repository", "[cert_meta_repository]",
#ifdef USE_REDIS_STORAGE
    RedisConfiguration,
#endif
#ifdef USE_SQL_STORAGE
    SqlConfiguration,
#endif
    MemConfiguration)
{
    TestType c;
    CertMetaRepositoryPtr repo = c.certMetaRepo;

    CertMeta cm = { .containerId = "1", .dssId = 1 };

    auto ctx = std::make_shared<Context>();

    SECTION("Exists by DSS ID")
    {
        DB::runWithRWTransaction(c.connection, [&](auto tx) {
            repo->save(ctx, tx, cm);
            REQUIRE(repo->existsByDssID(ctx, tx, 1));
            REQUIRE(!repo->existsByDssID(ctx, tx, 2));
        });
    }

    SECTION("Find by DSS ID")
    {
        DB::runWithRWTransaction(c.connection, [&](auto tx) {
            repo->save(ctx, tx, cm);
            auto res = repo->findByDssID(ctx, tx, 1);
            REQUIRE(res.has_value());
            REQUIRE(res.value() == cm);
            REQUIRE(!repo->findByDssID(ctx, tx, 2).has_value());
        });
    }

    SECTION("Find by DSS ID")
    {
        DB::runWithRWTransaction(c.connection, [&](auto tx) {
            repo->save(ctx, tx, cm);
            auto res = repo->find(ctx, tx, "1");
            REQUIRE(res.has_value());
            REQUIRE(res.value() == cm);
            REQUIRE(!repo->find(ctx, tx, "2").has_value());
        });
    }
}

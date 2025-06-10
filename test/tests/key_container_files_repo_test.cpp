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
#include <lib/key_containers/sql/key_container_files_repository.h>
#include <lib/key_containers/sql/key_containers_repository.h>
#include <lib/key_containers/sql/users_info_repository.h>
#endif
#include <lib/db/mem/connection.h>
#include <lib/key_containers/mem/key_container_files_repository.h>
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
    KeyContainerFilesRepositoryPtr filesRepo;
};

#ifdef USE_REDIS_STORAGE
struct RedisConfiguration : public Configuration {
    RedisConfiguration()
    {
        connection = createTestRedisConnection();
        usersInfoRepo = std::make_shared<Redis::UsersInfoRepository>();
        filesRepo = std::make_shared<Redis::KeyContainerFilesRepository>();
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
        filesRepo = std::make_shared<Sql::KeyContainerFilesRepository>();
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
        filesRepo = m.keyContainerFilesRepository().as_nullable();
    }
};

}

TEMPLATE_TEST_CASE("Key container files repository", "[key_container_files_repo]",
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

    auto kc1 = mockKeyContainer();
    kc1.userInfoId = u1.id;

    auto kcf1 = mockKeyContainerFile();
    auto kcf2 = mockKeyContainerFile();
    kcf2.id = "2";
    kcf2.name = "cert.pem";

    auto ctx = std::make_shared<Context>();

    SECTION("Save, find and delete by container id")
    {
        DB::runWithRWTransaction(c.connection, [&](auto tx) {
            c.usersInfoRepo->save(ctx, tx, u1);
            c.contRepo->save(ctx, tx, kc1);
            c.filesRepo->save(ctx, tx, kcf1);
            c.filesRepo->save(ctx, tx, kcf2);

            REQUIRE(c.filesRepo->findByContainerId(ctx, tx, kc1.id) == std::vector<KeyContainerFile> { kcf1, kcf2 });

            c.filesRepo->deleteByContainerId(ctx, tx, kc1.id);
            REQUIRE(c.filesRepo->findByContainerId(ctx, tx, kc1.id) == std::vector<KeyContainerFile> {});
        });
    }
}

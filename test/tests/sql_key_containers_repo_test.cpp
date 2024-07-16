// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <QDebug>
#include <QSqlDatabase>
#include <QStringList>

#include <lib/key_containers/sql_key_containers_repository.h>
#include <lib/key_containers/sql_users_info_repository.h>

#include "../mocks/mocked_entities.h"
#include "../tools.h"

using namespace KeyContainers;

TEST_CASE("SQL key containers repository", "[db]")
{
    auto c = createTestSqlConnection();
    SqlUsersInfoRepository usersInfoRepo;
    SqlKeyContainersRepository r;

    auto u1 = mockUserInfo();
    u1.id = "user1";
    u1.externalId = "123";

    auto u2 = mockUserInfo();
    u2.id = "user2";
    u2.externalId = "124";

    auto kc1 = mockKeyContainer();
    kc1.userInfoId = u1.id;

    auto kc2 = mockKeyContainer();
    kc2.id = "2";
    kc2.userInfoId = u2.id;
    kc2.name = "esia2";
    kc2.alias = "esia2";
    kc2.group = "org2";

    auto kc3 = mockKeyContainer();
    kc3.id = "3";
    kc3.userInfoId = u2.id;
    kc3.name = "esia3";
    kc3.alias = "esia3";
    kc3.group = "org2";

    SECTION("Save and find all")
    {
        DB::runWithRWTransaction(c, [&](auto tx) {
            usersInfoRepo.save(tx, u1);
            usersInfoRepo.save(tx, u2);
            r.save(tx, kc1);
            r.save(tx, kc1);
            r.save(tx, kc2);
            r.save(tx, kc3);

            REQUIRE(r.findAll(tx) == std::vector<KeyContainer> { kc1, kc2, kc3 });
            REQUIRE(r.findAll(tx, KeyContainers::KeyContainersFilter { .alias = "esia" })
                == std::vector<KeyContainer> { kc1 });
            REQUIRE(r.findAll(tx, KeyContainers::KeyContainersFilter { .ids = { kc1.id } })
                == std::vector<KeyContainer> { kc1 });
            REQUIRE(r.findAll(tx, KeyContainers::KeyContainersFilter { .groups = { "org1" } })
                == std::vector<KeyContainer> { kc1 });
            REQUIRE(r.findAll(tx, KeyContainers::KeyContainersFilter { .idOrNameOrAlias = "esia" })
                == std::vector<KeyContainer> { kc1 });
            REQUIRE(r.findAll(tx, KeyContainers::KeyContainersFilter { .idOrNameOrAlias = "esia key container" })
                == std::vector<KeyContainer> { kc1 });
            REQUIRE(r.findAll(tx, KeyContainers::KeyContainersFilter { .idOrNameOrAlias = kc1.id })
                == std::vector<KeyContainer> { kc1 });
            REQUIRE(r.findAll(tx, KeyContainers::KeyContainersFilter { .ownerExternalId = "124" })
                == std::vector<KeyContainer> { kc2, kc3 });
            REQUIRE(r.findAll(tx, {}, { .limit = 1 }) == std::vector<KeyContainer> { kc1 });
            REQUIRE(r.findAll(tx, {}, { .from = 1 }) == std::vector<KeyContainer> { kc2, kc3 });
            REQUIRE(r.findAll(tx, {}, { .from = 1, .limit = 2 }) == std::vector<KeyContainer> { kc2, kc3 });

            REQUIRE(r.count(tx, {}) == 3);
            REQUIRE(r.count(tx, KeyContainers::KeyContainersFilter { .ownerExternalId = "124" }) == 2);
        });
    }

    SECTION("Save and delete")
    {
        DB::runWithRWTransaction(c, [&](auto tx) {
            usersInfoRepo.save(tx, u1);
            usersInfoRepo.save(tx, u2);
            r.save(tx, kc1);
            r.save(tx, kc2);

            r.remove(tx, kc1.id);

            REQUIRE(r.findAll(tx) == std::vector<KeyContainer> { kc2 });
        });
    }
}

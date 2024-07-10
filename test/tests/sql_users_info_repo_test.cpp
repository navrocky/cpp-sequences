// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <QDebug>
#include <QSqlDatabase>
#include <QStringList>

#include <lib/key_containers/sql_users_info_repository.h>

#include "../mocks/mocked_entities.h"
#include "../tools.h"

using namespace KeyContainers;

TEST_CASE("SQL users info repository", "[db]")
{
    auto c = createTestSqlConnection();
    SqlUsersInfoRepository r;

    auto user = mockUserInfo();

    SECTION("Save and find one")
    {
        DB::runWithRWTransaction(c, [&](auto tx) { r.save(tx, user); });

        DB::runWithROTransaction(c, [&](auto tx) {
            REQUIRE(r.findOne(tx, KeyContainers::UsersInfoFilter { .ids = { "1", "2" } }) == user);
            REQUIRE(r.findOne(tx, KeyContainers::UsersInfoFilter { .ids = { "1", "2" } }) == user);
            REQUIRE(r.findOne(tx, KeyContainers::UsersInfoFilter { .ids = { "3" } }) == nonstd::nullopt);
            REQUIRE(r.findOne(tx, KeyContainers::UsersInfoFilter { .name = "john" }) == user);
            REQUIRE(r.findOne(tx, KeyContainers::UsersInfoFilter { .email = "john@example.com" }) == user);
            REQUIRE(r.findOne(tx, KeyContainers::UsersInfoFilter { .externalId = "123" }) == user);
            REQUIRE(r.findOne(tx, KeyContainers::UsersInfoFilter { .externalId = "124" }) == nonstd::nullopt);
        });
    }
    SECTION("Save twice")
    {
        DB::runWithRWTransaction(c, [&](auto tx) {
            r.save(tx, user);
            user.name = "Peter";
            r.save(tx, user);
            REQUIRE(r.findOne(tx, KeyContainers::UsersInfoFilter { .name = "Peter" }) == user);
        });
    }
}

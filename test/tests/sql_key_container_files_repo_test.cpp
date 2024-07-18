// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <QDebug>
#include <QSqlDatabase>
#include <QStringList>

#include <lib/key_containers/sql_key_container_files_repository.h>
#include <lib/key_containers/sql_key_containers_repository.h>
#include <lib/key_containers/sql_users_info_repository.h>

#include "../mocks/mocked_entities.h"
#include "../tools.h"

using namespace KeyContainers;

TEST_CASE("SQL key container files repository", "[db]")
{
    auto c = createTestSqlConnection();
    SqlUsersInfoRepository usersInfoRepo;
    SqlKeyContainersRepository contRepo;
    SqlKeyContainerFilesRepository filesRepo;

    auto u1 = mockUserInfo();

    auto kc1 = mockKeyContainer();
    kc1.userInfoId = u1.id;

    auto kcf1 = mockKeyContainerFile();
    auto kcf2 = mockKeyContainerFile();
    kcf2.id = "2";
    kcf2.name = "cert.pem";

    SECTION("Save and find by container id")
    {
        DB::runWithRWTransaction(c, [&](auto tx) {
            usersInfoRepo.save(tx, u1);
            contRepo.save(tx, kc1);
            filesRepo.save(tx, kcf1);
            filesRepo.save(tx, kcf2);

            REQUIRE(filesRepo.findByContainerId(tx, kc1.id) == std::vector<KeyContainerFile> { kcf1, kcf2 });
        });
    }
}

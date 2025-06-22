// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <lib/auth/std_permissions.h>
#include <lib/core/std_tools.h>
#include <lib/key_containers/key_containers.h>

#include <lib/core/id_generator.h>

#include "../mocks/mocked_entities.h"
#include "../mocks/mocked_roles_repository.h"
#include "../mocks/test_module.h"

using namespace KeyContainers;
using namespace Catch;

namespace {

struct Configuration {
    ContextPtr ctx;
    KeyContainers::KeyContainersServicePtr keyContainersService;
    KeyContainers::KeyContainersRepositoryPtr keyContainersRepository;
    KeyContainers::KeyContainerFilesRepositoryPtr keyContainerFilesRepository;
};

static const QString ROLE_UPLOADERS = "uploaders";
static const QString ROLE_SIGNERS = "signers";
static const QString ROLE_GROUP_MANAGERS = "group_managers";

static const QString GROUP_1 = "group1";
static const QString GROUP_2 = "group2";
static const QString GROUP_3 = "group3";

Configuration createConfiguration()
{
    TestModule m;

    auto ctx = mockContext({
        .id = "1",
        .groups = { GROUP_1, GROUP_2 },
        .roles = { ROLE_UPLOADERS, ROLE_SIGNERS },
    });

    m.rolesRepository = []() {
        std::vector<Auth::Role> roles = {
            {
                .name = ROLE_UPLOADERS,
                .permissions = {
                    { .name = Auth::StdPermissions::CONTAINERS_READ, .groupSpecifier = Auth::Permission::GroupSpecifier::ONLY_OWN },
                    { .name = Auth::StdPermissions::CONTAINERS_UPLOAD, .groupSpecifier = Auth::Permission::GroupSpecifier::ONLY_OWN },
                    { .name = Auth::StdPermissions::CONTAINERS_UPDATE, .groupSpecifier = Auth::Permission::GroupSpecifier::ONLY_OWN },
                    { .name = Auth::StdPermissions::CONTAINERS_DELETE, .groupSpecifier = Auth::Permission::GroupSpecifier::ONLY_OWN },
                }
            },
            {
                .name = ROLE_SIGNERS,
                .permissions = {
                    { .name = Auth::StdPermissions::CONTAINERS_READ, .groupSpecifier = Auth::Permission::GroupSpecifier::OWN_GROUP },
                }
            },
            {
                .name = ROLE_GROUP_MANAGERS,
                .permissions = {
                    { .name = Auth::StdPermissions::CONTAINERS_READ, .groupSpecifier = Auth::Permission::GroupSpecifier::OWN_GROUP },
                    { .name = Auth::StdPermissions::CONTAINERS_UPLOAD, .groupSpecifier = Auth::Permission::GroupSpecifier::OWN_GROUP },
                    { .name = Auth::StdPermissions::CONTAINERS_UPDATE, .groupSpecifier = Auth::Permission::GroupSpecifier::OWN_GROUP },
                    { .name = Auth::StdPermissions::CONTAINERS_DELETE, .groupSpecifier = Auth::Permission::GroupSpecifier::OWN_GROUP },
                }
            },
        };
        return makeNNShared<MockedRolesRepository>(roles);
    };

    auto keyContainersService = m.keyContainersService();

    return {
        .ctx = ctx,
        .keyContainersService = keyContainersService.as_nullable(),
        .keyContainersRepository = m.keyContainersRepository().as_nullable(),
        .keyContainerFilesRepository = m.keyContainerFilesRepository().as_nullable(),
    };
}

using Ids = std::set<Id>;

Ids mapToId(const std::vector<KeyContainers::KeyContainer>& containers)
{
    return containers >> mapToVector([](auto kc) { return kc.id; }) >> toSet();
}

}

TEST_CASE("Upload key containers", "[key_containers]")
{
    auto c = createConfiguration();
    SECTION("With upload permission")
    {
        auto fileBody = QString("body").toLatin1();

        auto kc = mockNewKeyContainer({
            .group = GROUP_1,
            .files = { {
                .name = "file1",
                .body = fileBody,
            } },
        });

        auto id = c.keyContainersService->upload(c.ctx, kc);

        auto containersRepo
            = std::dynamic_pointer_cast<KeyContainers::Mem::KeyContainersRepository>(c.keyContainersRepository);
        REQUIRE(!containersRepo->containers.empty());
        auto container = containersRepo->containers.begin()->second;
        REQUIRE(container.id == id);
        REQUIRE(container.name == kc.name);
        REQUIRE(container.group == kc.group);

        auto containerFilesRepo
            = std::dynamic_pointer_cast<KeyContainers::Mem::KeyContainerFilesRepository>(c.keyContainerFilesRepository);
        REQUIRE(!containerFilesRepo->files.empty());
        auto file = containerFilesRepo->files.begin()->second;
        REQUIRE(file.name == "file1");
        REQUIRE(file.keyContainerId == container.id);
        REQUIRE(file.body == fileBody);
    }

    SECTION("Upload and find by id")
    {
        auto id = c.keyContainersService->upload(c.ctx, mockNewKeyContainer());
        auto kc = c.keyContainersService->findById(c.ctx, id);
        REQUIRE(kc->id == id);
    }

    SECTION("Error without upload permission")
    {
        auto ctx = mockContext();
        REQUIRE_THROWS_WITH(c.keyContainersService->upload(ctx, mockNewKeyContainer()),
            Contains("Insufficient permissions: CONTAINERS_UPLOAD"));
    }

    SECTION("Read only own")
    {
        auto user1Ctx = mockContext({ .id = "1", .roles = { ROLE_UPLOADERS } });
        auto user2Ctx = mockContext({ .id = "2", .roles = { ROLE_UPLOADERS } });

        auto id1 = c.keyContainersService->upload(user1Ctx, mockNewKeyContainer({ .name = "test1" }));
        auto id2 = c.keyContainersService->upload(user2Ctx, mockNewKeyContainer({ .name = "test2" }));

        REQUIRE(mapToId(c.keyContainersService->findAll(user1Ctx)) == Ids { id1 });
        REQUIRE(mapToId(c.keyContainersService->findAll(user2Ctx)) == Ids { id2 });
    }

    SECTION("Find by id only own if can read only own")
    {
        auto user1Ctx = mockContext({ .id = "1", .roles = { ROLE_UPLOADERS } });
        auto user2Ctx = mockContext({ .id = "2", .roles = { ROLE_UPLOADERS } });

        auto id1 = c.keyContainersService->upload(user1Ctx, mockNewKeyContainer({ .name = "test1" }));
        auto id2 = c.keyContainersService->upload(user2Ctx, mockNewKeyContainer({ .name = "test2" }));

        REQUIRE(c.keyContainersService->findById(user1Ctx, id1)->id == id1);
        REQUIRE(c.keyContainersService->findById(user1Ctx, id2) == std::nullopt);
    }

    SECTION("Find by id of own group")
    {
        auto user1Ctx = mockContext({ .id = "1", .groups = { GROUP_1, GROUP_2 }, .roles = { ROLE_GROUP_MANAGERS } });
        auto user2Ctx = mockContext({ .id = "2", .groups = { GROUP_2, GROUP_3 }, .roles = { ROLE_UPLOADERS } });

        auto id1 = c.keyContainersService->upload(user1Ctx, mockNewKeyContainer({ .name = "test1" }));
        auto id2 = c.keyContainersService->upload(user2Ctx, mockNewKeyContainer({ .name = "test2", .group = GROUP_2 }));
        auto id3 = c.keyContainersService->upload(user2Ctx, mockNewKeyContainer({ .name = "test3", .group = GROUP_3 }));

        REQUIRE(c.keyContainersService->findById(user1Ctx, id1)->id == id1);
        REQUIRE(c.keyContainersService->findById(user1Ctx, id2)->id == id2);
        REQUIRE(c.keyContainersService->findById(user1Ctx, id3) == std::nullopt);
    }

    SECTION("Conflict by name on the same group")
    {
        c.keyContainersService->upload(c.ctx, mockNewKeyContainer({ .group = GROUP_1 }));
        REQUIRE_THROWS(c.keyContainersService->upload(c.ctx, mockNewKeyContainer({ .group = GROUP_1 })));
        c.keyContainersService->upload(c.ctx, mockNewKeyContainer({ .group = GROUP_2 }));
    }

    SECTION("Cannot upload to someone else's group")
    {
        auto ctx = mockContext({
            .groups = { GROUP_2 },
            .roles = { ROLE_UPLOADERS },
        });
        REQUIRE_THROWS(c.keyContainersService->upload(ctx, mockNewKeyContainer({ .group = GROUP_1 })));
    }

    SECTION("Use first user group for upload")
    {
        auto ctx = mockContext({
            .groups = { GROUP_1 },
            .roles = { ROLE_UPLOADERS },
        });
        auto id = c.keyContainersService->upload(ctx, mockNewKeyContainer({}));
        REQUIRE(c.keyContainersService->findById(ctx, id).value().group == GROUP_1);
    }

    SECTION("Read only own group")
    {
        auto user1Ctx = mockContext({
            .id = "1",
            .groups = { GROUP_1 },
            .roles = { ROLE_UPLOADERS },
        });
        auto user2Ctx = mockContext({
            .id = "2",
            .groups = { GROUP_2 },
            .roles = { ROLE_UPLOADERS },
        });
        auto user3Ctx = mockContext({
            .id = "3",
            .groups = { GROUP_1 },
            .roles = { ROLE_SIGNERS },
        });

        auto id1 = c.keyContainersService->upload(user1Ctx, mockNewKeyContainer({}));
        c.keyContainersService->upload(user2Ctx, mockNewKeyContainer({}));

        REQUIRE(mapToId(c.keyContainersService->findAll(user3Ctx)) == Ids { id1 });
    }

    SECTION("Cannot read anything if can view your own group and no group is defined for user")
    {
        auto user1Ctx = mockContext({
            .id = "1",
            .groups = { GROUP_1 },
            .roles = { ROLE_GROUP_MANAGERS },
        });
        auto user2Ctx = mockContext({
            .id = "2",
            .groups = {},
            .roles = { ROLE_GROUP_MANAGERS },
        });

        c.keyContainersService->upload(user1Ctx, mockNewKeyContainer({ .name = "test1" }));
        c.keyContainersService->upload(user1Ctx, mockNewKeyContainer({ .name = "test2" }));
        auto id = c.keyContainersService->upload(user2Ctx, mockNewKeyContainer({}));

        REQUIRE(mapToId(c.keyContainersService->findAll(user2Ctx)) == Ids { id });
    }
}

TEST_CASE("Update key containers", "[key_containers]")
{
    auto c = createConfiguration();

    SECTION("Success update own container")
    {
        auto user1Ctx = mockContext({
            .id = "1",
            .groups = {},
            .roles = { ROLE_UPLOADERS },
        });
        auto id = c.keyContainersService->upload(user1Ctx, mockNewKeyContainer({ .name = "test1" }));
        c.keyContainersService->update(user1Ctx, id, { .name = "Updated" });
    }
    SECTION("Success update container of own group")
    {
        auto user1Ctx = mockContext({
            .id = "1",
            .groups = { GROUP_1 },
            .roles = { ROLE_UPLOADERS },
        });
        auto user2Ctx = mockContext({
            .id = "2",
            .groups = { GROUP_1 },
            .roles = { ROLE_GROUP_MANAGERS },
        });
        auto id = c.keyContainersService->upload(user1Ctx, mockNewKeyContainer({ .name = "test1" }));
        c.keyContainersService->update(user2Ctx, id, { .name = "Updated" });
    }
    SECTION("Success change container group to another own group")
    {
        auto user1Ctx = mockContext({
            .id = "1",
            .groups = { GROUP_1, GROUP_2 },
            .roles = { ROLE_GROUP_MANAGERS },
        });
        auto id = c.keyContainersService->upload(user1Ctx, mockNewKeyContainer({}));
        c.keyContainersService->update(user1Ctx, id, { .group = GROUP_1 });
        c.keyContainersService->update(user1Ctx, id, { .group = GROUP_2 });
        REQUIRE_THROWS(c.keyContainersService->update(user1Ctx, id, { .group = GROUP_3 }));
    }
    SECTION("Cannot update container group if user does not a member of any group")
    {
        auto user1Ctx = mockContext({
            .id = "1",
            .groups = {},
            .roles = { ROLE_GROUP_MANAGERS },
        });
        auto id = c.keyContainersService->upload(user1Ctx, mockNewKeyContainer({}));
        REQUIRE_THROWS(c.keyContainersService->update(user1Ctx, id, { .group = GROUP_1 }));
    }
    SECTION("Cannot update container if it owns by another group")
    {
        auto user1Ctx = mockContext({
            .id = "1",
            .groups = { GROUP_1 },
            .roles = { ROLE_GROUP_MANAGERS },
        });
        auto user2Ctx = mockContext({
            .id = "2",
            .groups = { GROUP_2 },
            .roles = { ROLE_GROUP_MANAGERS },
        });

        auto id = c.keyContainersService->upload(user1Ctx, mockNewKeyContainer({ .name = "test1" }));
        REQUIRE_THROWS(c.keyContainersService->update(user2Ctx, id, { .name = "Updated" }));
    }
}

TEST_CASE("Remove key containers", "[key_containers]")
{
    auto c = createConfiguration();

    // Успешное удаление своего контейнера разрешено
    SECTION("Can remove own container")
    {
        auto id = c.keyContainersService->upload(c.ctx, { .name = "test" });
        c.keyContainersService->deleteById(c.ctx, id);
        REQUIRE(!c.keyContainersService->findById(c.ctx, id).has_value());
    }

    // Запрещено удаление чужого контейнера, если есть разрешение удалять только свои контейнеры
    SECTION("Cannot remove someone else's container")
    {
        auto ctxUploader = mockContext({ .id = "1", .groups = {}, .roles = { "uploaders" } });
        auto ctxDeleter = mockContext({ .id = "2", .groups = {}, .roles = { "uploaders" } });

        auto id = c.keyContainersService->upload(ctxUploader, { .name = "test" });
        REQUIRE_THROWS(c.keyContainersService->deleteById(ctxDeleter, id));
    }

    // Запрещено удаление контейнера чужой группы, если есть разрешение удалять контейнеры группы
    SECTION("Cannot remove container of another group")
    {
        auto ctxUploader = mockContext({ .id = "1", .groups = { "group1" }, .roles = { "group_managers" } });
        auto ctxDeleter = mockContext({ .id = "2", .groups = { "group2" }, .roles = { "group_managers" } });

        auto id = c.keyContainersService->upload(ctxUploader, { .name = "test" });
        REQUIRE_THROWS(c.keyContainersService->deleteById(ctxDeleter, id));
    }

    // Разрешено удаление контейнера своей группы
    SECTION("Can remove container of own group")
    {
        auto ctxUploader = mockContext({ .id = "1", .groups = { "group1" }, .roles = { "group_managers" } });
        auto ctxDeleter = mockContext({ .id = "2", .groups = { "group1" }, .roles = { "group_managers" } });

        auto id = c.keyContainersService->upload(ctxUploader, { .name = "test" });
        c.keyContainersService->deleteById(ctxDeleter, id);
        REQUIRE(!c.keyContainersService->findById(ctxUploader, id).has_value());
    }
}

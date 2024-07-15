// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <lib/auth/std_permissions.h>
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
    ContextPtr ctxMikeNoGroup;
    KeyContainers::KeyContainersServicePtr keyContainersService;
    KeyContainers::KeyContainersRepositoryPtr keyContainersRepository;
    KeyContainers::KeyContainerFilesRepositoryPtr keyContainerFilesRepository;
};

Configuration createConfiguration()
{
    TestModule m;

    auto ctx = mockContext({
        .id = "1",
        .groups = { "group1", "group2" },
        .roles = { "signers", "uploaders" },
    });

    auto ctxMikeNoGroup = mockContext({
        .id = "2",
        .roles = { "signers", "uploaders" },
    });

    m.rolesRepository = []() {
        std::vector<Auth::Role> roles = {
            {
                .name = "uploaders",
                .permissions = {
                    { .name = Auth::StdPermissions::CONTAINERS_UPLOAD },
                    { .name = Auth::StdPermissions::CONTAINERS_DELETE },
                }
            },
            {
                .name = "signers",
                .permissions = {
                    {.name = Auth::StdPermissions::CONTAINERS_READ, .groups = Auth::Permission::GroupSpecifier::OWN_GROUP }
                }
            },
            {
                .name = "group_managers",
                .permissions = {
                    { .name = Auth::StdPermissions::CONTAINERS_READ, .groups = Auth::Permission::GroupSpecifier::OWN_GROUP },
                    { .name = Auth::StdPermissions::CONTAINERS_UPLOAD, .groups = Auth::Permission::GroupSpecifier::OWN_GROUP },
                    { .name = Auth::StdPermissions::CONTAINERS_DELETE, .groups = Auth::Permission::GroupSpecifier::OWN_GROUP },
                }
            },
        };
        return std::make_shared<MockedRolesRepository>(roles);
    };

    auto keyContainersService = m.keyContainersService();

    return {
        .ctx = ctx,
        .ctxMikeNoGroup = ctxMikeNoGroup,
        .keyContainersService = keyContainersService,
        .keyContainersRepository = m.keyContainersRepository(),
        .keyContainerFilesRepository = m.keyContainerFilesRepository(),
    };
}

}

TEST_CASE("Upload key containers", "[key_containers]")
{
    SECTION("with upload permission")
    {
        auto c = createConfiguration();
        auto fileBody = QString("body").toLatin1();
        c.keyContainersService->upload(c.ctx,
            {
                .name = "test",
                .group = "group1",
                .files = { {
                    .name = "file1",
                    .body = fileBody,
                } },
            });
        auto containersRepo
            = std::dynamic_pointer_cast<KeyContainers::MemKeyContainersRepository>(c.keyContainersRepository);
        REQUIRE(!containersRepo->containers.empty());
        auto container = containersRepo->containers.begin()->second;
        REQUIRE(container.group == "group1");

        auto containerFilesRepo
            = std::dynamic_pointer_cast<KeyContainers::MemKeyContainerFilesRepository>(c.keyContainerFilesRepository);
        REQUIRE(!containerFilesRepo->files.empty());
        auto file = containerFilesRepo->files.begin()->second;
        REQUIRE(file.name == "file1");
        REQUIRE(file.keyContainerId == container.id);
        REQUIRE(file.body == fileBody);
    }

    SECTION("without upload permission")
    {
        auto c = createConfiguration();
        c.ctx->userInfo->roles.clear();
        REQUIRE_THROWS_WITH(c.keyContainersService->upload(c.ctx,
                                {
                                    .name = "test",
                                }),
            Contains("Insufficient permissions: CONTAINERS_UPLOAD"));
    }

    SECTION("and find by id")
    {
        auto c = createConfiguration();
        auto id = c.keyContainersService->upload(c.ctx, { .name = "test" });
        auto kc = c.keyContainersService->findById(c.ctx, id);
        REQUIRE(kc->id == id);
    }

    SECTION("read only own")
    {
        auto c = createConfiguration();
        c.keyContainersService->upload(c.ctx, { .name = "test" });

        auto id = c.keyContainersService->upload(c.ctxMikeNoGroup, { .name = "test2" });

        auto r = c.keyContainersService->findAll(c.ctxMikeNoGroup, {}, {});
        REQUIRE(r.items.size() == 1);
        REQUIRE(r.items[0].id == id);
    }

    SECTION("conflict by name on the same group")
    {
        auto c = createConfiguration();
        c.keyContainersService->upload(c.ctx, { .name = "test", .group = "group1" });
        REQUIRE_THROWS(c.keyContainersService->upload(c.ctx, { .name = "test", .group = "group1" }));
        c.keyContainersService->upload(c.ctx, { .name = "test", .group = "group2" });
    }

    SECTION("to someone else's group")
    {
        auto c = createConfiguration();
        auto ctxMike = mockContext({
            .id = "2",
            .login = "Mike",
            .groups = { "group2" },
            .roles = { "uploaders" },
        });

        REQUIRE_THROWS(c.keyContainersService->upload(ctxMike, { .name = "test", .group = "group1" }));
    }

    SECTION("read only own group")
    {
        auto c = createConfiguration();
        c.ctx->userInfo->groups = { "group1" };

        auto ctxMike = mockContext({
            .id = "2",
            .login = "Mike",
            .groups = { "group2" },
            .roles = { "uploaders" },
        });

        c.keyContainersService->upload(c.ctx, { .name = "test" });
        c.keyContainersService->upload(ctxMike, { .name = "test" });
    }
}

TEST_CASE("Remove key containers", "[key_containers]")
{
    // Успешное удаление своего контейнера разрешено
    SECTION("Can remove own container")
    {
        auto c = createConfiguration();
        auto id = c.keyContainersService->upload(c.ctx, { .name = "test" });
        c.keyContainersService->deleteById(c.ctx, id);
        REQUIRE(!c.keyContainersService->findById(c.ctx, id).has_value());
    }

    // Запрещено удаление чужого контейнера, если есть разрешение удалять только свои контейнеры
    SECTION("Cannot remove someone else's container")
    {
        auto c = createConfiguration();
        auto ctxUploader = mockContext({ .id = "1", .groups = {}, .roles = { "uploaders" } });
        auto ctxDeleter = mockContext({ .id = "2", .groups = {}, .roles = { "uploaders" } });

        auto id = c.keyContainersService->upload(ctxUploader, { .name = "test" });
        REQUIRE_THROWS(c.keyContainersService->deleteById(ctxDeleter, id));
    }

    // Запрещено удаление контейнера чужой группы, если есть разрешение удалять контейнеры группы
    SECTION("Cannot remove container of another group")
    {
        auto c = createConfiguration();
        auto ctxUploader = mockContext({ .id = "1", .groups = { "group1" }, .roles = { "group_managers" } });
        auto ctxDeleter = mockContext({ .id = "2", .groups = { "group2" }, .roles = { "group_managers" } });

        auto id = c.keyContainersService->upload(ctxUploader, { .name = "test" });
        REQUIRE_THROWS(c.keyContainersService->deleteById(ctxDeleter, id));
    }

    // Разрешено удаление контейнера своей группы
    SECTION("Can remove container of own group")
    {
        auto c = createConfiguration();
        auto ctxUploader = mockContext({ .id = "1", .groups = { "group1" }, .roles = { "group_managers" } });
        auto ctxDeleter = mockContext({ .id = "2", .groups = { "group1" }, .roles = { "group_managers" } });

        auto id = c.keyContainersService->upload(ctxUploader, { .name = "test" });
        c.keyContainersService->deleteById(ctxDeleter, id);
        REQUIRE(!c.keyContainersService->findById(ctxUploader, id).has_value());
    }
}

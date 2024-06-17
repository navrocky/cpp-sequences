// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <lib/auth/std_permissions.h>
#include <lib/key_containers/key_containers.h>

#include <lib/core/id_generator.h>

#include "../mocks/mocked_roles_repository.h"
#include "../mocks/test_module.h"

using namespace KeyContainers;
using namespace Catch;

TEST_CASE("Upload key container", "[key_containers]")
{
    TestModule m;

    auto ctx = std::make_shared<Context>();
    ctx->userInfo = User {
        .id = "1",
        .login = "John",
        .groups = { "group1", "group2" },
        .roles = { "signers", "uploaders" },
    };

    m.rolesRepository = []() {
        return std::make_shared<MockedRolesRepository>(std::vector<Auth::Role> {
            { .name = "uploaders", .permissions = { { .name = Auth::StdPermissions::CONTAINERS_UPLOAD } } },
            { .name = "signers", .permissions = { { .name = Auth::StdPermissions::CONTAINERS_READ } } },
            { .name = "group_managers",
                .permissions = {
                 { .name = Auth::StdPermissions::CONTAINERS_READ, .groups = Auth::Permission::GroupSpecifier::OWN_GROUP },
                 { .name = Auth::StdPermissions::CONTAINERS_UPLOAD, .groups = Auth::Permission::GroupSpecifier::OWN_GROUP },
                }
            },
        });
    };

    auto keyContainersService = m.keyContainersService();
    auto fileBody = QString("body").toLatin1();

    SECTION("with upload permission")
    {
        keyContainersService->upload(ctx,
            {
                .name = "test",
                .group = "group1",
                .files = { {
                    .name = "file1",
                    .body = fileBody,
                } },
            });
        auto containersRepo
            = std::dynamic_pointer_cast<KeyContainers::MemKeyContainersRepository>(m.keyContainersRepository());
        REQUIRE(!containersRepo->containers.empty());
        auto container = containersRepo->containers.begin()->second;
        REQUIRE(container.group == "group1");

        auto containerFilesRepo
            = std::dynamic_pointer_cast<KeyContainers::MemKeyContainerFilesRepository>(m.keyContainerFilesRepository());
        REQUIRE(!containerFilesRepo->files.empty());
        auto file = containerFilesRepo->files.begin()->second;
        REQUIRE(file.name == "file1");
        REQUIRE(file.keyContainerId == container.id);
        REQUIRE(file.body == fileBody);
    }

    SECTION("without upload permission")
    {
        ctx->userInfo->roles.clear();
        REQUIRE_THROWS_WITH(keyContainersService->upload(ctx,
                                {
                                    .name = "test",
                                }),
            Contains("Insufficient permissions: CONTAINERS_UPLOAD"));
    }

    SECTION("and find by id")
    {
        auto id = keyContainersService->upload(ctx, { .name = "test" });
        auto c = keyContainersService->findById(ctx, id);
        REQUIRE(c->id == id);
    }

    SECTION("read only own")
    {
        auto ctxMike = std::make_shared<Context>();
        ctxMike->userInfo = User {
            .id = "2",
            .login = "Mike",
            .roles = { "signers", "uploaders" },
        };

        keyContainersService->upload(ctx, { .name = "test" });

        auto id = keyContainersService->upload(ctxMike, { .name = "test2" });

        auto r = keyContainersService->findAll(ctxMike, {}, {});
        REQUIRE(r.size() == 1);
        REQUIRE(r[0].id == id);
    }

    SECTION("conflict by name on the same group")
    {
        keyContainersService->upload(ctx, { .name = "test", .group = "group1" });
        REQUIRE_THROWS(keyContainersService->upload(ctx, { .name = "test", .group = "group1" }));
        keyContainersService->upload(ctx, { .name = "test", .group = "group2" });
    }

    SECTION("to someone else's group")
    {
        auto ctxMike = std::make_shared<Context>();
        ctxMike->userInfo = User {
            .id = "2",
            .login = "Mike",
            .groups = { "group2" },
            .roles = { "uploaders" },
        };

        REQUIRE_THROWS(keyContainersService->upload(ctxMike, { .name = "test", .group = "group1" }));
    }

    SECTION("read only own group")
    {
        ctx->userInfo->groups = { "group1" };

        auto ctxMike = std::make_shared<Context>();
        ctxMike->userInfo = User {
            .id = "2",
            .login = "Mike",
            .groups = { "group2" },
            .roles = { "uploaders" },
        };

        keyContainersService->upload(ctx, { .name = "test" });
        keyContainersService->upload(ctxMike, { .name = "test" });
    }
}

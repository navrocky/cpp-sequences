#include "config_roles_repository.h"

#include <lib/auth/std_permissions.h>
#include <lib/core/exception.h>
#include <lib/core/std_tools.h>

namespace Auth {

ConfigRolesRepository::ConfigRolesRepository(const Config::ConfigNode& configNode)
{
    const auto& permissions = Auth::StdPermissions::getAll();

    roles.push_back(Role {
        .name = "superadmin",
        .permissions
        = permissions >> mapToVector([](const auto& p) { return Permission::fromStringDefinition(p + ":ALL"); }),
    });

    for (const auto& n : configNode["roles"].optList()) {
        roles.push_back(Role {
            .name = n["name"].getRequired<QString>(),
            .permissions = n["permissions"].optList() >> mapToVector([](const auto& n) {
                return Permission::fromStringDefinition(n.template getRequired<QString>());
            }),
        });
    };
}

std::vector<Role> ConfigRolesRepository::findAll(const RolesFilter& filter)
{
    std::vector<Role> result;
    for (const auto& r : roles) {
        if (!filter.roleNames.empty()) {
            if (!(filter.roleNames >> contains(r.name)))
                continue;
        }
        result.push_back(r);
    }
    return result;
}
}

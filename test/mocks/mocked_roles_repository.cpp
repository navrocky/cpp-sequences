#include "mocked_roles_repository.h"

#include <lib/core/std_tools.h>

MockedRolesRepository::MockedRolesRepository(const std::vector<Auth::Role>& roles)
    : roles(roles)
{
}

std::vector<Auth::Role> MockedRolesRepository::findAll(const Auth::RolesFilter& filter)
{
    std::vector<Auth::Role> result;
    for (const auto& r : roles) {
        if (!filter.roleNames.empty()) {
            if (!(filter.roleNames >> contains(r.name)))
                continue;
        }
        result.push_back(r);
    }
    return result;
}

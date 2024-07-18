#pragma once

#include <lib/core/config.h>

#include "roles.h"

namespace Auth {

class ConfigRolesRepository : public RolesRepository {
public:
    ConfigRolesRepository(const Core::ConfigNode& configNode);

    std::vector<Role> findAll(const RolesFilter& filter) override;

private:
    std::vector<Role> roles;
};
}

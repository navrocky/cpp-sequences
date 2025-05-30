#pragma once

#include <lib/config/config_node.h>

#include "roles.h"

namespace Auth {

class ConfigRolesRepository : public RolesRepository {
public:
    ConfigRolesRepository(const Config::ConfigNode& configNode);

    std::vector<Role> findAll(const RolesFilter& filter) override;

private:
    std::vector<Role> roles;
};
}

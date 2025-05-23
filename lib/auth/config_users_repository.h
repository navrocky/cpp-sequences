#pragma once

#include <lib/config/config_node.h>

#include "definitions.h"
#include "users.h"

namespace Auth {

class ConfigUsersRepository : public UsersRepository {
public:
    struct Opts {
        Config::ConfigNode configNode;
        RolesRepositoryNNPtr rolesRepository;
    };

    ConfigUsersRepository(const Opts& opts);

    std::optional<User> findByLogin(const QString& userName) override;

private:
    std::optional<User> findByLoginImpl(const QString& userName);

    std::vector<User> users;
};
}

#pragma once

#include <lib/core/config.h>

#include "definitions.h"
#include "users.h"

namespace Auth {

class ConfigUsersRepository : public UsersRepository {
public:
    struct Opts {
        Core::ConfigNode configNode;
        RolesRepositoryNNPtr rolesRepository;
    };

    ConfigUsersRepository(const Opts& opts);

    std::optional<User> findByLogin(const QString& userName) override;

private:
    std::optional<User> findByLoginImpl(const QString& userName);

    std::vector<User> users;
};
}

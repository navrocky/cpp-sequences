#pragma once

#include <lib/core/config.h>

#include "users.h"

namespace Auth {

class ConfigUsersRepository : public UsersRepository {
public:
    ConfigUsersRepository(const Core::ConfigNode& configNode);

    std::optional<User> findByLogin(const QString& userName) override;

private:
    std::optional<User> findByLoginImpl(const QString& userName);

    std::vector<User> users;
};
}

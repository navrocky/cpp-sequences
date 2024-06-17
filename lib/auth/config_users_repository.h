#pragma once

#include <lib/core/config.h>

#include "users.h"

namespace Auth {

class ConfigUsersRepository : public UsersRepository {
public:
    ConfigUsersRepository(const Core::ConfigNode& configNode);

    nonstd::optional<User> findByLogin(const QString& userName) override;

private:
    nonstd::optional<User> findByLoginImpl(const QString& userName);

    std::vector<User> users;
};
}

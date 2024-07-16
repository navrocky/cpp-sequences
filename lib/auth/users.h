#pragma once

#include <optional>

#include <QString>

#include <lib/core/user.h>

namespace Auth {

class UsersRepository {
public:
    virtual ~UsersRepository() { }

    virtual std::optional<User> findByLogin(const QString& userName) = 0;
};

QString calcPasswordSha256(const QString& v);

}

#pragma once

#include <QString>

#include <lib/core/optional.hpp>
#include <lib/core/user.h>

namespace Auth {

class UsersRepository {
public:
    virtual ~UsersRepository() { }

    virtual nonstd::optional<User> findByLogin(const QString& userName) = 0;
};

QString calcPasswordSha256(const QString& v);

}

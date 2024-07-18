#pragma once

#include <set>

#include "types.h"

struct User {
    Id id;
    QString login;
    QString email;
    QString passwordSha256;
    std::set<QString> groups;
    std::set<QString> roles;
};

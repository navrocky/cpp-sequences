#pragma once

#include <set>

#include <QString>

namespace Auth {
namespace StdPermissions {

extern const QString CONTAINERS_UPLOAD;
extern const QString CONTAINERS_READ;

const std::set<QString>& getAll();

}
}

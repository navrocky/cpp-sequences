#pragma once

#include <set>

#include <QString>

namespace Auth {
namespace StdPermissions {

extern const QString SKIP_AUDIT;
extern const QString CONTAINERS_READ;
extern const QString CONTAINERS_UPLOAD;
extern const QString CONTAINERS_UPDATE;
extern const QString CONTAINERS_DELETE;

const std::set<QString>& getAll();

}
}

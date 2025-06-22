#include "std_permissions.h"

namespace Auth {
namespace StdPermissions {

const QString SKIP_AUDIT = "SKIP_AUDIT";
const QString CONTAINERS_READ = "CONTAINERS_READ";
const QString CONTAINERS_UPLOAD = "CONTAINERS_UPLOAD";
const QString CONTAINERS_UPDATE = "CONTAINERS_UPDATE";
const QString CONTAINERS_DELETE = "CONTAINERS_DELETE";

const std::set<QString>& getAll()
{
    static std::set<QString> result = {
        SKIP_AUDIT,
        CONTAINERS_READ,
        CONTAINERS_UPLOAD,
        CONTAINERS_UPDATE,
        CONTAINERS_DELETE,
    };
    return result;
}

}
}

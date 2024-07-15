#include "std_permissions.h"

namespace Auth {
namespace StdPermissions {

const QString CONTAINERS_READ = "CONTAINERS_READ";
const QString CONTAINERS_UPLOAD = "CONTAINERS_UPLOAD";
const QString CONTAINERS_DELETE = "CONTAINERS_DELETE";

const std::set<QString>& getAll()
{
    static std::set<QString> result = {
        CONTAINERS_READ,
        CONTAINERS_UPLOAD,
        CONTAINERS_DELETE,
    };
    return result;
}

}
}

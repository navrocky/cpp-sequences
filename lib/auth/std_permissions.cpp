#include "std_permissions.h"

namespace Auth {
namespace StdPermissions {

const QString CONTAINERS_UPLOAD = "CONTAINERS_UPLOAD";
const QString CONTAINERS_READ = "CONTAINERS_READ";

const std::set<QString>& getAll()
{
    static std::set<QString> result = {
        CONTAINERS_UPLOAD,
        CONTAINERS_READ,
    };
    return result;
}

}
}

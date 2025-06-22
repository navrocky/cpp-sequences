#include "roles.h"

#include <lib/core/exception.h>

#include "std_permissions.h"

namespace Auth {

class InvalidPermissionSpecifier : public Core::IllegalArgumentException {
public:
    InvalidPermissionSpecifier(const QString& permission)
        : Core::IllegalArgumentException(QString("<97cbe766> Invalid permission specifier: %1").arg(permission))
    {
    }
};

Permission::GroupSpecifier parseGroupSpecifier(const QString& s)
{
    if (s == "ONLY_OWN")
        return Permission::GroupSpecifier::ONLY_OWN;
    if (s == "OWN_GROUP")
        return Permission::GroupSpecifier::OWN_GROUP;
    if (s == "ALL")
        return Permission::GroupSpecifier::ALL;
    throw Core::IllegalArgumentException(QString("<79c94de6> Invalid group specifier: %1").arg(s));
}

QString validatePermission(const QString& p)
{
    const auto& allPerms = Auth::StdPermissions::getAll();
    if (!(allPerms >> contains(p)))
        throw Core::IllegalArgumentException(QString("<359258e3> Invalid permission \"%1\". Possile permissions: %2")
                                                 .arg(p, allPerms >> joinToString(", ")));
    return p;
}

Permission Permission::fromStringDefinition(const QString& s)
{
    auto parts = s.split(":");
    if (parts.size() > 2)
        throw InvalidPermissionSpecifier(s);

    auto permissionName = validatePermission(parts[0].toUpper().trimmed());
    auto groupSpecifier
        = parts.size() > 1 ? parseGroupSpecifier(parts[1].toUpper().trimmed()) : GroupSpecifier::ONLY_OWN;

    return {
        .name = permissionName,
        .groupSpecifier = groupSpecifier,
    };
}

}

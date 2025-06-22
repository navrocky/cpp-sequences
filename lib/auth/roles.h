#pragma once

#include <set>
#include <vector>

#include <QString>

#include <lib/core/types.h>
#include <lib/db/connection.h>

namespace Auth {

struct Permission {

    enum class GroupSpecifier {
        /** Access to the only own objects */
        ONLY_OWN = 0,
        /** Access to objects of the own group */
        OWN_GROUP = 1,
        /** Access to all objects */
        ALL = 2
    };

    QString name;
    GroupSpecifier groupSpecifier = GroupSpecifier::ONLY_OWN;

    static Permission fromStringDefinition(const QString& permissionDefinition);
};

struct Role {
    QString name;
    std::vector<Permission> permissions;
};

struct RolesFilter {
    std::set<QString> roleNames;
};

class RolesRepository {
public:
    virtual ~RolesRepository() { }
    virtual std::vector<Role> findAll(const RolesFilter& filter = RolesFilter()) = 0;
};

}

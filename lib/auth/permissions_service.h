#pragma once

#include <set>

#include <QString>

#include <lib/core/context.h>

#include "definitions.h"
#include "roles.h"

namespace Auth {

class PermissionsService {
public:
    struct Opts {
        RolesRepositoryPtr rolesRepository;
    };
    PermissionsService(const Opts& opts);
    nonstd::optional<Permission::GroupSpecifier> hasPermission(const ContextPtr& ctx,
                                                               const QString& permissionName);
    Permission::GroupSpecifier checkPermission(const ContextPtr& ctx, const QString& permissionName);

private:
    std::vector<Auth::Permission> getPermissions(const ContextPtr& ctx);


    Opts opts;
};



}

#include "permissions_service.h"

#include <set>

#include <lib/core/exception.h>

using Permissions = std::vector<Auth::Permission>;

Q_DECLARE_METATYPE(Permissions);

namespace Auth {

PermissionsService::PermissionsService(const Opts& opts)
    : opts(opts)
{
}

std::optional<Permission::GroupSpecifier> PermissionsService::hasPermission(
    const ContextPtr& ctx, const QString& permissionName)
{
    Permissions permissions;
    auto p = ctx->state["permissions"];
    if (p.isNull()) {
        permissions = getPermissions(ctx);
        ctx->state["permissions"] = QVariant::fromValue(permissions);
    } else {
        permissions = p.value<Permissions>();
    }

    auto it
        = std::find_if(permissions.begin(), permissions.end(), [&](const auto& p) { return p.name == permissionName; });
    if (it == permissions.end())
        return std::nullopt;
    return it->groupSpecifier;
}

Permission::GroupSpecifier PermissionsService::checkPermission(const ContextPtr& ctx, const QString& permissionName)
{
    auto spec = hasPermission(ctx, permissionName);
    if (!spec.has_value())
        throw Core::ForbiddenException("<c2cf490d>", { permissionName });
    return *spec;
}

std::vector<Permission> PermissionsService::getPermissions(const ContextPtr& ctx)
{
    std::map<QString, Permission> permissions;
    auto roles = ctx->userInfo.has_value() && !ctx->userInfo->roles.empty()
        ? opts.rolesRepository->findAll({ .roleNames = ctx->userInfo->roles })
        : std::vector<Role>();

    for (const auto& role : roles) {
        for (const auto& p : role.permissions) {
            auto it = permissions.find(p.name);
            if (it != permissions.end()) {
                if (p.groupSpecifier > it->second.groupSpecifier)
                    permissions[p.name] = p;
            } else {
                permissions[p.name] = p;
            }
        }
    }

    return permissions >> mapToVector([](const auto& p) { return p.second; });
}
}

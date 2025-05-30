#include "config_users_repository.h"

#include <QCryptographicHash>

#include <lib/core/std_tools.h>

#include "roles.h"

namespace Auth {

ConfigUsersRepository::ConfigUsersRepository(const Opts& opts)
{
    auto username = opts.configNode["username"].getOrDefault<QString>().trimmed();
    if (!username.isEmpty()) {
        auto password = opts.configNode["password"].getRequired<QString>().trimmed();
        User u = {
            .id = username,
            .login = username,
            .passwordSha256 = calcPasswordSha256(password),
            .roles = { "superadmin" },
        };
        users.push_back(u);
    }

    for (const auto& n : opts.configNode["users"].optList()) {

        auto passwordSha256 = n["passwordSha256"].getOrDefault<QString>();
        const auto& password = n["password"].getOrDefault<QString>();
        if (passwordSha256.isEmpty() && !password.isEmpty()) {
            passwordSha256 = calcPasswordSha256(password);
        }

        auto login = n["login"].getRequired<QString>();

        if (findByLoginImpl(login).has_value())
            throw Core::IllegalArgumentException(
                QString("<406e16ae> User with login \"%1\" already defined").arg(login));

        // Отдельно обрабатываем группы. Пользователю всегда необходимо указать группы. Пустой список быть не может,
        // необходимо указать явно "*" для доступа ко всем группам.
        auto groups = n["groups"].reqList()
            >> mapToVector([](const auto& n) { return n.template getRequired<QString>(); }) >> toSet();
        if (groups.empty())
            throw Core::IllegalArgumentException(
                QString("<40224352> Groups for user \"%1\" cannot be empty. Use [\"*\"] to allow access to all groups")
                    .arg(login));
        if (groups >> contains(QString("*")))
            groups = {}; // пустой список групп даёт доступ ко всем группам

        User u = {
            .id = login,
            .login = login,
            .email = n["email"].getOrDefault<QString>(),
            .passwordSha256 = passwordSha256,
            .groups = n["groups"].reqList() >> mapToVector([](const auto& n) { return n.template getRequired<QString>(); }) >> toSet(),
            .roles = n["roles"].optList() >> mapToVector([&](const auto& n) {
                auto roleName = n.template getRequired<QString>();
                if (opts.rolesRepository->findAll({ .roleNames = { roleName } }).empty())
                    throw Core::IllegalArgumentException(
                        QString("<dc227e14> Role \"%1\" undefined for user \"%2\"").arg(roleName, login));
                return roleName;
            }) >> toSet(),
        };

        if (std::find_if(users.begin(), users.end(), [&login](const auto& u) { return u.id == login; }) != users.end())
            throw Core::AlreadyExistsException(QString("<39573252> User with login=\"%1\" already exists").arg(login));

        users.push_back(u);
    }
}

std::optional<User> ConfigUsersRepository::findByLogin(const QString& userName) { return findByLoginImpl(userName); }

std::optional<User> ConfigUsersRepository::findByLoginImpl(const QString& userName)
{
    auto it = std::find_if(users.begin(), users.end(), [&](const auto& u) { return u.login == userName; });
    if (it == users.end())
        return std::nullopt;
    return *it;
}

}

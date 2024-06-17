#include "config_users_repository.h"

#include <QCryptographicHash>

#include <lib/core/std_tools.h>

namespace Auth {

ConfigUsersRepository::ConfigUsersRepository(const Core::ConfigNode& configNode)
{
    auto username = configNode["username"].optStr().trimmed();
    if (!username.isEmpty()) {
        auto password = configNode["password"].reqStr().trimmed();
        User u = {
            .id = username,
            .login = username,
            .passwordSha256 = calcPasswordSha256(password),
            .roles = { "superadmin" },
        };
        users.push_back(u);
    }

    for (const auto& n : configNode["users"].optList()) {

        QString passwordSha256 = n["passwordSha256"].optStr();
        QString password = n["password"].optStr();
        if (passwordSha256.isEmpty() && !password.isEmpty()) {
            passwordSha256 = calcPasswordSha256(password);
        }

        auto login = n["login"].reqStr();

        if (findByLoginImpl(login).has_value())
            throw Core::IllegalArgumentException(
                QString("<406e16ae> User with login \"%1\" already defined").arg(login));

        User u = {
            .id = login,
            .login = login,
            .email = n["email"].optStr(),
            .passwordSha256 = passwordSha256,
            .groups = n["groups"].optList() >> mapToVector([](const auto& n) { return n.reqStr(); }) >> toSet(),
            .roles = n["roles"].optList() >> mapToVector([](const auto& n) { return n.reqStr(); }) >> toSet(),
        };

        if (std::find_if(users.begin(), users.end(), [&login](const auto& u) { return u.id == login; }) != users.end())
            throw Core::AlreadyExistsException(QString("<39573252> User with login=\"%1\" already exists").arg(login));

        users.push_back(u);
    }
}

nonstd::optional<User> ConfigUsersRepository::findByLogin(const QString& userName) { return findByLoginImpl(userName); }

nonstd::optional<User> ConfigUsersRepository::findByLoginImpl(const QString& userName)
{
    auto it = std::find_if(users.begin(), users.end(), [&](const auto& u) { return u.login == userName; });
    if (it == users.end())
        return nonstd::nullopt;
    return *it;
}

}

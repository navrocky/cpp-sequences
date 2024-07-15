#include "mocked_entities.h"

#include <QJsonDocument>

KeyContainers::UserInfo mockUserInfo(const KeyContainers::UserInfo& ui)
{
    return {
        .id = ui.id.isEmpty() ? "1" : ui.id,
        .externalId = ui.externalId.isEmpty() ? "123" : ui.externalId,
        .name = ui.name.isEmpty() ? "john" : ui.name,
        .email = ui.email.isEmpty() ? "john@example.com" : ui.email,
        .createdAt
        = ui.createdAt.isNull() ? QDateTime::fromString("2024-01-01T12:00:00Z", Qt::DateFormat::ISODate) : ui.createdAt,
        .groups = ui.groups.empty() ? std::set<QString> { "org1", "org2" } : ui.groups,
        .roles = ui.roles.empty() ? std::set<QString> { "admins", "users" } : ui.roles,
    };
}

KeyContainers::KeyContainer mockKeyContainer()
{
    return {
        .id = "1",
        .name = "esia key container",
        .alias = "esia",
        .userInfoId = "1",
        .createdAt = QDateTime::fromString("2024-01-01T12:00:00Z", Qt::DateFormat::ISODate),
        .group = "org1",
        .metadata = QJsonDocument::fromJson("{\"additional\":\"data\"}").toVariant(),
    };
}

KeyContainers::KeyContainerFile mockKeyContainerFile()
{
    return {
        .id = "1",
        .name = "key.pem",
        .keyContainerId = "1",
        .body = QString("test").toUtf8(),
    };
}

ContextPtr mockContext(const User& ui) { return std::make_shared<Context>(Context { .userInfo = mockUser(ui) }); }

User mockUser(const User& user)
{
    return User {
        .id = user.id.isEmpty() ? "1" : user.id,
        .login = user.login.isEmpty() ? "John" : user.login,
        .groups = user.groups.empty() ? std::set<QString> { "group1", "group2" } : user.groups,
        .roles = user.roles.empty() ? std::set<QString> { "signers", "uploaders" } : user.roles,
    };
}

#include "mocked_entities.h"

#include <QJsonDocument>

KC::UserInfo mockUserInfo(const KC::UserInfo& ui)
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

KC::NewKeyContainer mockKeyContainer(const KC::NewKeyContainer& kc)
{
    auto res = kc;
    if (res.name.isEmpty())
        res.name = "test";
    return res;
}

KC::KeyContainerFile mockKeyContainerFile()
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
    auto result = user;
    if (result.id.isEmpty())
        result.id = "1";
    if (result.login.isEmpty())
        result.login = "John";
    return result;
}

#include "mocked_entities.h"

#include <QJsonDocument>

KeyContainers::UserInfo mockUserInfo()
{
    return {
        .id = "1",
        .externalId = "123",
        .name = "john",
        .email = "john@example.com",
        .createdAt = QDateTime::fromString("2024-01-01T12:00:00Z", Qt::DateFormat::ISODate),
        .groups = { "org1", "org2" },
        .roles = { "admins", "users" },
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

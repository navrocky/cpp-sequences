#pragma once

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>

#include <lib/core/exception.h>
#include <lib/core/types.h>

template <typename T>
QJsonValue toJson(const T&)
{
    static_assert(false, "toJson not implemented for type");
}

template <typename T>
QJsonDocument toJsonDocument(const T& v)
{
    auto jsonValue = toJson(v);
    switch (jsonValue.type()) {
        case QJsonValue::Array:
            return QJsonDocument(jsonValue.toArray());
        case QJsonValue::Object:
            return QJsonDocument(jsonValue.toObject());
        default:
            throw Core::InternalErrorException("<6f763001>");
    }
}

template <typename T>
QJsonValue toJson(const PaginatedResult<T>& result)
{
    QJsonObject o;
    o["total"] = (int)result.total;
    QJsonArray items;
    for (const auto& item : result.items) {
        items.append(toJson(item));
    }
    o["items"] = items;
    return o;
}

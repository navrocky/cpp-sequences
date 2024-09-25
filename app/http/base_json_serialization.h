#pragma once

#include <vector>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>

#include <lib/core/exception.h>
#include <lib/core/types.h>

template <typename T>
QJsonValue toJson(const T&);

inline QJsonValue toJson(const QString& s) { return s; }

template <typename T>
QJsonValue toJson(const std::vector<T>& vec)
{
    QJsonArray arr;
    for (const auto& v : vec) {
        arr.append(toJson(v));
    }
    return arr;
}

template <typename T>
QJsonValue toJson(const PaginatedResult<T>& result)
{
    QJsonObject o;
    o["total"] = (int)result.total;
    o["items"] = toJson(result.items);
    return o;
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

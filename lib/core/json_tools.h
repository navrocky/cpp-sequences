#pragma once

#include <optional>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "exception.h"

namespace Core {
namespace Json {

class JsonParsingException : public IllegalArgumentException {
public:
    JsonParsingException(const QString& uid, const QByteArray& json, const QJsonParseError& error);

private:
    QString getErrorPlace(const QByteArray& json, int offset);
};

QJsonDocument parseDocument(const QByteArray& data);

}
}

struct ToJsonMarker { };
inline ToJsonMarker toJson() { return {}; }

struct ToQStringMarker { };
inline ToQStringMarker toQString() { return {}; }

inline QString operator>>(const QString& s, const ToQStringMarker& m) { return s; }

template <typename T>
struct ToModelMarker { };
template <typename T>
inline ToModelMarker<T> toModel()
{
    return {};
}

template <typename T>
struct ToOptModelMarker { };
template <typename T>
inline ToOptModelMarker<T> toOptModel()
{
    return {};
}

template <typename T>
std::optional<T> operator>>(const QVariant& v, const ToOptModelMarker<T>& m)
{
    if (v.isNull())
        return std::nullopt;
    return v >> toModel<T>();
}

inline QJsonValue operator>>(bool v, const ToJsonMarker& m) { return v; }
inline QJsonValue operator>>(int v, const ToJsonMarker& m) { return v; }
inline QJsonValue operator>>(const QString& v, const ToJsonMarker& m) { return v; }
inline QJsonValue operator>>(const QDateTime& dt, const ToJsonMarker& m) { return dt.toString(Qt::ISODate); }

template <typename T>
QJsonValue operator>>(const std::optional<T>& opt, const ToJsonMarker& m)
{
    return opt.has_value() ? opt.value() >> toJson() : QJsonValue();
}

inline QJsonValue operator>>(const QVariant& v, const ToJsonMarker& m) { return QJsonValue::fromVariant(v); }

template <typename T>
QJsonValue operator>>(const std::vector<T>& vec, const ToJsonMarker& m)
{
    QJsonArray arr;
    for (const auto& v : vec) {
        arr.push_back(v >> toJson());
    }
    return arr;
}



template <typename K, typename V>
QJsonValue operator>>(const std::map<K, V>& map, const ToJsonMarker& m)
{
    QJsonObject obj;
    for (const auto& p : map) {
        obj[p.first >> toQString()] = p.second >> toJson();
    }
    return obj;
}

template <typename... Args>
QJsonValue operator>>(const std::variant<Args...>& v, const ToJsonMarker& m)
{
    QJsonValue res;
    std::visit([&](auto&& arg) { res = arg >> toJson(); }, v);
    return res;
}

template <typename T>
QJsonDocument toJsonDocument(const T& v)
{
    auto jsonValue = v >> toJson();
    switch (jsonValue.type()) {
        case QJsonValue::Array:
            return QJsonDocument(jsonValue.toArray());
        case QJsonValue::Object:
            return QJsonDocument(jsonValue.toObject());
        default:
            throw Core::InternalErrorException("<6f763001>");
    }
}

// can serialize any QJsonValue to json
template <typename T>
QString toJsonString(const T& v)
{
    auto jsonValue = v >> toJson();
    switch (jsonValue.type()) {
        case QJsonValue::Array:
        case QJsonValue::Object:
            return toJsonDocument(v).toJson(QJsonDocument::JsonFormat::Compact);
        default: {
            auto json = QJsonDocument(QJsonArray({ jsonValue })).toJson(QJsonDocument::JsonFormat::Compact);
            return json.mid(1, json.size() - 2);
        }
    }
}

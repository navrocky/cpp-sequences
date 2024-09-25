// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <lib/core/std_tools.h>
#include <lib/core/http_tools.h>
#include <lib/core/types.h>
#include <lib/cp_dss/certificates_service.h>


TEST_CASE("std::set tools", "[tools]")
{
    std::set<int> s = { 1, 2, 3 };

    REQUIRE(s >> contains(1));
    REQUIRE(s >> contains(1, 2));
    REQUIRE(!(s >> contains(4)));
}

TEST_CASE("Convert route to RX", "[tools]")
{
    REQUIRE(Core::convertRouteToRx("/keys/{id}").toStdString() == QString("^\\/keys\\/(?<id>[^/]+)\\/?$").toStdString());
    REQUIRE(Core::convertRouteToRx("/keys/**").toStdString() == QString("^\\/keys\\/.*$").toStdString());
    REQUIRE(Core::convertRouteToRx("/keys/{id}/values/**").toStdString() == QString("^\\/keys\\/(?<id>[^/]+)\\/values\\/.*$").toStdString());
    REQUIRE(Core::convertRouteToRx("/").toStdString() == QString("^\\/$").toStdString());
    REQUIRE(Core::convertRouteToRx("/v2/calc_digest").toStdString() == QString("^\\/v2\\/calc_digest\\/?$").toStdString());
}

#include <vector>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>

template <typename T>
QJsonValue toJson(const T&);

// template <typename T>
// QJsonDocument toJsonDocument(const T& v)
// {
//     auto jsonValue = toJson(v);
//     switch (jsonValue.type()) {
//     case QJsonValue::Array:
//         return QJsonDocument(jsonValue.toArray());
//     case QJsonValue::Object:
//         return QJsonDocument(jsonValue.toObject());
//     default:
//         throw Core::InternalErrorException("<6f763001>");
//     }
// }


// template <>
// inline QJsonValue toJson<QString>(const QString& s)
// {
//     return s;
// }

template <typename T>
QJsonValue toJson(const std::vector<T>& result)
{
    QJsonObject o;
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



namespace Dss{
struct Certificate {
    QString id;
};
}

QJsonValue toJson(const Dss::Certificate& result)
{
    QJsonObject o;
    return o;
}



TEST_CASE("Serialize", "[tools]")
{
    std::vector<Dss::Certificate> vs;

    auto v = toJsonDocument(vs);


}

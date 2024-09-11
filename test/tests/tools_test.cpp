// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <lib/core/std_tools.h>
#include <lib/core/http_tools.h>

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

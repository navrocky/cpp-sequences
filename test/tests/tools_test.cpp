// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <lib/core/std_tools.h>

TEST_CASE("std::set tools", "[tools]")
{
    std::set<int> s = { 1, 2, 3 };

    REQUIRE(s >> contains(1));
    REQUIRE(s >> contains(1, 2));
    REQUIRE(!(s >> contains(4)));
}

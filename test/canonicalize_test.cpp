// clazy:excludeall=non-pod-global-static

#include "catch.hpp"

#include <lib/canonicalize.h>

using namespace std;

TEST_CASE("Canonicalize xml", "[xml]")
{
    REQUIRE(canonicalize("xml") == "xml was canonicalized");
}

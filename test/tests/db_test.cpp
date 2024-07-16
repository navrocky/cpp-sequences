// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <test/tools.h>

TEST_CASE("Migrate SQL database", "[db]")
{
    createTestSqlConnection();
}

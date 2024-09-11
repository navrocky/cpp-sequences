// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <lib/db/connection_pool.h>
#include <lib/core/std_tools.h>
#include <test/tools.h>

namespace {
Q_LOGGING_CATEGORY(log, "db_test")
}

TEST_CASE("Migrate SQL database", "[db]") { createTestSqlConnection(); }

struct TestConnection {
    int id;
};
using TestConnectionPtr = std::shared_ptr<TestConnection>;

class TestConnectionProvider {
public:
    TestConnectionPtr allocate()
    {
        auto c = std::make_shared<TestConnection>(TestConnection { .id = ++currentId });
        connections.push_back(c);
        return c;
    }
    void close(const TestConnectionPtr& conn)
    {
        auto it = std::find(connections.begin(), connections.end(), conn);
        if (it == connections.end())
            throw std::runtime_error("<4bb0c2c0>");
        connections.erase(it);
    }

    int size() const { return connections.size(); }

private:
    std::vector<TestConnectionPtr> connections;
    int currentId = 0;
};

TEST_CASE("Connection pool", "[db]")
{
    TestConnectionProvider provider;
    auto pool = DB::ConnectionPool<TestConnectionPtr>(log, {
        .size = 2,
        .allocate = [&]() { return provider.allocate(); },
        .close = [&](const auto& conn) { provider.close(conn); },
    });

    SECTION("Get and release")
    {
        auto conn1 = pool.getConnection();
        auto conn2 = pool.getConnection();
        auto conn3 = pool.getConnection();
        REQUIRE(conn1->connection->id == 1);
        REQUIRE(conn2->connection->id == 2);
        REQUIRE(conn3->connection->id == 3);
        REQUIRE(provider.size() == 3);

        conn1.reset();
        REQUIRE(provider.size() == 2);
        conn2.reset();
        REQUIRE(provider.size() == 2);
        conn3.reset();
        REQUIRE(provider.size() == 2);

        auto conn4 = pool.getConnection();
        REQUIRE(conn4->connection->id == 2);
        auto conn5 = pool.getConnection();
        REQUIRE(conn5->connection->id == 3);
        auto conn6 = pool.getConnection();
        REQUIRE(conn6->connection->id == 4);
    }

    SECTION("Free connections after destroy pool")
    {
        {
            auto pool = DB::ConnectionPool<TestConnectionPtr>(log, {
                .size = 2,
                .allocate = [&]() { return provider.allocate(); },
                .close = [&](const auto& conn) { provider.close(conn); },
            });

            auto conn1 = pool.getConnection();
            auto conn2 = pool.getConnection();

            REQUIRE(provider.size() == 2);
        }

        REQUIRE(provider.size() == 0);
    }

    SECTION("Invalidate")
    {
        auto conn1 = pool.getConnection();
        conn1->invalidate();
        conn1.reset();
        REQUIRE(provider.size() == 0);
        auto conn2 = pool.getConnection();
        REQUIRE(provider.size() == 1);
        REQUIRE(conn2->connection->id == 2);
    }
}

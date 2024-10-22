// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <lib/core/std_tools.h>
#include <lib/db/sql/builder.h>

using namespace DB::Sql;

TEST_CASE("Insert into", "[sql_builder]")
{
    auto b = insertInto("table")->set("id", 1)->set("title", "Test");
    REQUIRE(b->getSql().toStdString() == "INSERT INTO \"table\" (\"id\", \"title\") VALUES (?, ?)");
    REQUIRE(b->getValues() == std::vector<QVariant> { 1, "Test" });
}

TEST_CASE("Select", "[sql_builder]")
{
    SECTION("simple")
    {
        auto b = select()->allFields()->fromTable("table", "t");
        REQUIRE(b->getSql().toStdString() == "SELECT * FROM \"table\" t");
        REQUIRE(b->getValues() == std::vector<QVariant> {});
    }
    SECTION("two tables")
    {
        auto b = select()->allFields()->fromTable("table1", "t1")->fromTable("table2", "t2");
        REQUIRE(b->getSql().toStdString() == "SELECT * FROM \"table1\" t1, \"table2\" t2");
        REQUIRE(b->getValues() == std::vector<QVariant> {});
    }
    SECTION("where simple condition")
    {
        auto b = select()
                     ->allFields()
                     ->fromTable("table", "t")
                     ->where(combineWithAnd({ eq(ident("id"), value("123")), value(true) }));
        REQUIRE(b->getSql().toStdString() == "SELECT * FROM \"table\" t WHERE (\"id\" = ? AND ?)");
        REQUIRE(b->getValues() == std::vector<QVariant> { "123", true });
    }
    SECTION("where in operator")
    {
        auto b = select()->allFields()->fromTable("table", "t")->where(in(ident("id"), { value("123") }));
        REQUIRE(b->getSql().toStdString() == "SELECT * FROM \"table\" t WHERE \"id\" IN (?)");
        REQUIRE(b->getValues() == std::vector<QVariant> { "123" });
    }
}

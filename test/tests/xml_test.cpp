// clazy:excludeall=non-pod-global-static

#include <QDebug>
#include <QStringList>

#include <lib/3rdparty/catch/catch.hpp>
#include <test/tools.h>

#include <lib/core/finalize.h>
#include <lib/xml/document.h>
#include <lib/xml/smev3_transform.h>

using namespace std;
using namespace Catch;

SCENARIO("Working with XML", "[xml]")
{
    GIVEN("valid Smev3 data")
    {
        auto xml = XML::Document::readFromByteArray(readResource("smev3_data.xml"));

        WHEN("search existing element by ID")
        {
            auto elem = xml.findElementById("SIGNED_BY_CALLER");
            THEN("element found") { REQUIRE(elem.has_value()); }
            THEN("element name was correct") { REQUIRE(elem->getName() == "SenderProvidedRequestData"); }
        }

        WHEN("serialize")
        {
            auto str = QString::fromLocal8Bit(xml.toByteArray());
            THEN("size is correct") { REQUIRE(str.split("\n").size() == 21); }
            THEN("contains right tag") { REQUIRE(str.contains("StartPeriod")); }
        }
    }

    GIVEN("broken XML")
    {
        auto xml = readResource("broken.xml");
        WHEN("parse")
        {
            THEN("throws on error")
            {
                REQUIRE_THROWS_WITH(XML::Document::readFromByteArray(xml), Contains("00a18753"));
            }
        }
    }
}

TEST_CASE("Canonicalize XML document", "[xml]")
{
    auto doc = XML::Document::readFromByteArray(readResource("smev3_data_2.xml"));
    auto elem = doc.findElementById("SIGNED_BY_CALLER");
    auto doc2 = doc.canonicalize(elem.value());
    auto str = QString::fromLocal8Bit(doc.toByteArray());
}

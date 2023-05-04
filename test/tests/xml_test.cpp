// clazy:excludeall=non-pod-global-static

#include <QDebug>
#include <QStringList>

#include <lib/3rdparty/catch/catch.hpp>
#include <test/tools.h>

#include <lib/core/finalize.h>
#include <lib/xml/document.h>
#include <lib/xml/c14n_transform.h>
#include <lib/xml/smev3_transform.h>
#include <lib/xml/transform.h>

using namespace std;
using namespace Catch;
using namespace XML;

SCENARIO("Working with XML", "[xml]")
{
    GIVEN("valid Smev3 data")
    {
        auto xml = Document::readFromByteArray(readResource("smev3_data.xml"));

        WHEN("search existing element by ID")
        {
            auto elem = xml.findElementById("SIGNED_BY_CALLER");
            THEN("element found") { REQUIRE(!elem.isNull()); }
            THEN("element name was correct") { REQUIRE(elem.getName() == "SenderProvidedRequestData"); }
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
                REQUIRE_THROWS_WITH(Document::readFromByteArray(xml), Contains("00a18753"));
            }
        }
    }
}

TEST_CASE("Canonicalize existing XML document", "[xml]")
{
    auto canonicalizationReference = readResource("smev3_data_canonicalized.xml");
    auto doc = Document::readFromByteArray(readResource("smev3_data.xml"));
    auto elem = doc.findElementById("SIGNED_BY_CALLER");

    Transforms transforms;
    transforms.add<C14NTransform>();

    auto canonicalized = transforms.transform(elem);
    REQUIRE(canonicalized.trimmed().toStdString() == canonicalizationReference.trimmed().toStdString());
}

TEST_CASE("Create document", "[xml]")
{
    auto doc = Document::create("1.0");
    auto elem = doc.createElement("test");
    elem.setAttr("attr", "value");

    REQUIRE(elem.toByteArray().toStdString() == "<test attr=\"value\"/>");

    auto inner = doc.createElementNS("http://example.com", "ns:inner");
    auto text = doc.createTextNode("text");
    inner.appendChild(std::move(text));
    elem.appendChild(std::move(inner));
    doc.setRootElement(std::move(elem));
    auto xml = doc.toByteArray().toStdString();

    REQUIRE(xml
        == "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
           "<test attr=\"value\">"
           "<ns:inner xmlns:ns=\"http://example.com\">text</ns:inner>"
           "</test>\n");
}

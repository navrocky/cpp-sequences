// clazy:excludeall=non-pod-global-static

#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QStringList>

#include <lib/3rdparty/catch/catch.hpp>
#include <test/tools.h>

#include <lib/core/finalize.h>
#include <lib/xml/document.h>
#include <lib/xml/remove_formatting_transform.h>
#include <lib/xml/smev3_transform.h>

using namespace std;
using namespace XML;
using namespace Catch;

TEST_CASE("Transform XML with Smev3 alg", "[xml]")
{
    std::vector<QString> cases = { "case1", "case2", "case3", "case4", "case5", "space_in_elements" };
    for (const auto& caseName : cases) {
        SECTION(QString("Case \"%1\"").arg(caseName).toStdString())
        {
            auto xmlFile = "smev3_transform/" + caseName + ".xml";
            auto refXmlFile = "smev3_transform/" + caseName + "_out.xml";
            auto dirtyXml = readResource(xmlFile);
            Smev3Transform transform;
            auto doc = Document::readFromByteArray(dirtyXml);
            TransformInput input { doc, doc.getRootElement(), dirtyXml };
            auto result = transform.transform(input);
            auto reference = QString::fromUtf8(readResource(refXmlFile)).trimmed().toStdString();
            REQUIRE(result.toStdString() == reference);
        }
    }
}

TEST_CASE("Transform XML with remove formatting alg", "[xml]")
{
    std::vector<QString> cases = { "case1", "case2", "case3", "case4", "case5", "space_in_elements" };
    for (const auto& caseName : cases) {
        SECTION(QString("Case \"%1\"").arg(caseName).toStdString())
        {
            auto xmlFile = "remove_formatting_transform/" + caseName + ".xml";
            auto refXmlFile = "remove_formatting_transform/" + caseName + "_out.xml";
            auto dirtyXml = readResource(xmlFile);
            RemoveFormattingTransform transform;
            auto doc = Document::readFromByteArray(dirtyXml);
            TransformInput input { doc, doc.getRootElement(), dirtyXml };
            auto result = transform.transform(input).trimmed().toStdString();
            auto reference = readResource(refXmlFile).trimmed().toStdString();
            REQUIRE(result == reference);
        }
    }
}

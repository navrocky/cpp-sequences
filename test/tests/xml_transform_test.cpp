// clazy:excludeall=non-pod-global-static

#include <QDebug>
#include <QFile>
#include <QStringList>

#include <lib/3rdparty/catch/catch.hpp>
#include <test/tools.h>

#include <lib/core/finalize.h>
#include <lib/xml/document.h>
#include <lib/xml/smev3_transform.h>

using namespace std;
using namespace Catch;

SCENARIO("Transform XML", "[xml]")
{
    GIVEN("dirty XML")
    {
        auto dirtyXml = readResource("smev3_before_transformation.xml");

        WHEN("apply SMEV3 transformation")
        {
            XML::Smev3Transform transform;
            auto result = transform.transform(dirtyXml);

            THEN("result match to valid sample")
            {
                auto sample = QString::fromUtf8(readResource("smev3_after_transformation.xml"))
                                  .trimmed()
                                  .toUtf8()
                                  .toStdString();
                REQUIRE(result.toStdString() == sample);
            }
        }
    }
}

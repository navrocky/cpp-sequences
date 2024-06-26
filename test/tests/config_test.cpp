// clazy:excludeall=non-pod-global-static

#include <stdlib.h>

#include <QMap>

#include <lib/3rdparty/catch/catch.hpp>
#include <test/tools.h>

#include <lib/core/config.h>
#include <lib/core/env_config_value_provider.h>

class TestConfigValueProvider : public Core::ConfigValueProvider {
public:
    QString name() const override { return "test"; }
    QVariant getValue(const QString& varName) const override
    {
        if (varName == "null")
            return QVariant();
        return varName;
    }
};

using namespace std;
using namespace Catch;

TEST_CASE("Config: Subst variables", "[config]")
{
    auto providers = std::make_shared<Core::ConfigValueProviders>();
    providers->add<TestConfigValueProvider>();

    SECTION("Valid subst string")
    {
        using Map = QMap<QString, QVariant>;
        using List = QList<QVariant>;

        Map m = {
            { "key", "${simple} ${test://with_type} ${null} ${null:-default}" },
            { "boolVal", true },
            { "obj", Map { { "key", "${value}" } } },
            { "strlist", List { "${value1}", "${value2}" } },
            { "list", List { Map { { "key", "${value}" } } } },
        };

        Core::ConfigNode config(Core::substitude(providers, m));
        REQUIRE(config["key"].reqStr().toStdString() == "simple with_type  default");
        REQUIRE(config["obj.key"].reqStr().toStdString() == "value");
        REQUIRE(config["strlist.1"].reqStr().toStdString() == "value2");
        REQUIRE(config["list.0.key"].reqStr().toStdString() == "value");
        REQUIRE(config["boolVal"].optBool(false) == true);
        REQUIRE(config["boolVal"].optBool(true) == true);
        REQUIRE(config["nonExistingBoolVal"].optBool(true) == true);
        REQUIRE(config["nonExistingBoolVal"].optBool(false) == false);
    }

    SECTION("Invalid provider type")
    {
        QMap<QString, QVariant> m;
        m["value"] = "${invalid://with_type}";
        REQUIRE_THROWS(Core::substitude(providers, m));
    }

    SECTION("Invalid subst format")
    {
        QMap<QString, QVariant> m;
        m["value"] = "${test:/with_type}";
        REQUIRE_THROWS(Core::substitude(providers, m));
    }

    SECTION("Getting null")
    {
        QMap<QString, QVariant> m;
        m["value"] = "${null}";
        Core::ConfigNode config(Core::substitude(providers, m));
        REQUIRE(config["value"].isNull());
    }

    SECTION("Getting empty string if null and spaces")
    {
        QMap<QString, QVariant> m;
        m["value"] = " ${null} ";
        Core::ConfigNode config(Core::substitude(providers, m));
        REQUIRE(config["value"].reqStr() == "  ");
    }
}

TEST_CASE("Config: Read ENV variables", "[config]")
{
    Core::EnvConfigValueProvider provider;

    SECTION("Read existing variable")
    {
        setenv("TEST", "TEST_VALUE", true);
        REQUIRE(provider.getValue("TEST") == "TEST_VALUE");
    }

    SECTION("Read non existing variable") { REQUIRE(provider.getValue("NOT_EXISTS").isNull()); }
}

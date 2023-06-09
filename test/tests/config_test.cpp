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
        QMap<QString, QVariant> m;
        m["value"] = "${simple} ${test://with_type} ${null} ${null:-default}";
        Core::ConfigNode config(providers, m);
        REQUIRE(config["value"].reqStr().toStdString() == "simple with_type  default");
    }

    SECTION("Invalid provider type")
    {
        QMap<QString, QVariant> m;
        m["value"] = "${invalid://with_type}";
        Core::ConfigNode config(providers, m);
        REQUIRE_THROWS(config["value"]);
    }

    SECTION("Invalid subst format")
    {
        QMap<QString, QVariant> m;
        m["value"] = "${test:/with_type}";
        Core::ConfigNode config(providers, m);
        REQUIRE_THROWS(config["value"]);
    }

    SECTION("Getting null")
    {
        QMap<QString, QVariant> m;
        m["value"] = "${null}";
        Core::ConfigNode config(providers, m);
        REQUIRE(config["value"].isNull());
    }

    SECTION("Getting empty string if null and spaces")
    {
        QMap<QString, QVariant> m;
        m["value"] = " ${null} ";
        Core::ConfigNode config(providers, m);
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

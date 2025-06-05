// clazy:excludeall=non-pod-global-static

#include <QMap>

#include <lib/3rdparty/catch/catch.hpp>
#include <test/tools.h>

#include <lib/config/config_node.h>
#include <lib/config/env_config_provider.h>
#include <lib/config/env_config_value_provider.h>
#include <lib/config/qvariant_config_provider.h>

using namespace std;
using namespace Config;
using namespace Catch;

class TestConfigValueProvider : public ConfigValueProvider {
public:
    QString name() const override { return "test"; }
    QVariant getValue(const QString& varName) const override
    {
        if (varName == "null")
            return QVariant();
        return varName;
    }
};

TEST_CASE("Config: Read ENV variables", "[config]")
{
    EnvConfigValueProvider provider;

    SECTION("Read existing variable")
    {
        setenv("TEST", "TEST_VALUE", true);
        REQUIRE(provider.getValue("TEST") == "TEST_VALUE");
    }

    SECTION("Read non existing variable") { REQUIRE(provider.getValue("NOT_EXISTS").isNull()); }
}

TEST_CASE("Config path", "[config]")
{
    SECTION("Successfully parse path")
    {
        REQUIRE_NOTHROW(Path::parse("key"));
        REQUIRE_NOTHROW(Path::parse("key.item"));
        REQUIRE_NOTHROW(Path::parse("key.item.0"));
        REQUIRE_NOTHROW(Path::parse("key.item.123"));
        auto p = Path::parse("key.list.123.item");
        REQUIRE(p.items().size() == 4);
        REQUIRE(std::get<Path::Key>(p.items()[0]).value == "key");
        REQUIRE(std::get<Path::Key>(p.items()[1]).value == "list");
        REQUIRE(std::get<Path::Index>(p.items()[2]).value == 123);
        REQUIRE(std::get<Path::Key>(p.items()[3]).value == "item");
    }
    SECTION("Path parsing error")
    {
        REQUIRE_THROWS(Path::parse("key..list"));
        REQUIRE_THROWS(Path::parse("key."));
        REQUIRE_THROWS(Path::parse(".key"));
        REQUIRE_THROWS(Path::parse("+-.key"));
    }
}

TEST_CASE("Node config", "[config]")
{
    auto m = QVariantMap {
        { "key", "value" },
        { "substSimple", "${simple}" },
        { "invalidSubst", "${invalid://with_type}" },
        { "testSubst", "${test://with_type}" },
        { "null", "${null}" },
        { "nullWithDefaultSubst", "${null:-default}" },
        { "list",
            QVariantList {
                QVariantMap {
                    { "item1", "itemValue1" },
                },
                QVariantMap {
                    { "item2", "itemValue2" },
                },
            } },
    };
    auto configValueProviders = std::make_shared<ConfigValueProviders>();
    configValueProviders->add<TestConfigValueProvider>();

    auto ctx = makeNNShared<Context>(Context {
        .configProviders = { makeNNShared<QVariantConfigProvider>(m) },
        .configValueProviders = configValueProviders,
    });
    ConfigNode n(ctx);

    SECTION("Get values")
    {
        REQUIRE(n["key"].getRequired<std::string>() == "value");
        REQUIRE(n["invalid"].getOrDefault<std::string>() == "");
        REQUIRE(n["list.0.item1"].getRequired<std::string>() == "itemValue1");
        REQUIRE(n["list.1.item2"].getRequired<std::string>() == "itemValue2");
    }
    SECTION("Get list")
    {
        auto list = n["list"].reqList();
        REQUIRE(list[0]["item1"].getRequired<std::string>() == "itemValue1");
        REQUIRE(list[1]["item2"].getRequired<std::string>() == "itemValue2");
    }
    SECTION("Get subst")
    {
        REQUIRE(n["substSimple"].getOrDefault<std::string>() == "simple");
        REQUIRE_THROWS(n["invalidSubst"].getOrDefault<std::string>());
        REQUIRE(n["substSimple"].getOrDefault<std::string>() == "simple");
        REQUIRE(n["testSubst"].getOrDefault<std::string>() == "with_type");
        REQUIRE(n["nullWithDefaultSubst"].getOrDefault<std::string>() == "default");
        REQUIRE(n["null"].getOrDefault<std::string>() == "");
    }
    SECTION("Get with ignore case")
    {
        REQUIRE(n["KeY"].getRequired<std::string>() == "value");
    }
}

TEST_CASE("Env config provider", "[config]")
{
    const char* envp[] = {
        "SIGNER_KEY=value",
        "SIGNER_LIST_0_ITEM1=itemValue1",
        "SIGNER_LIST_1_ITEM2=itemValue2",
        "SIGNER_SIMPLE_OBJ_KEY1=val1",
        "SIGNER_SIMPLE_OBJ_KEY2=val2",
        nullptr,
    };

    EnvConfigProvider provider(EnvConfigProvider::Opts {
        .prefix = "SIGNER_",
        .envp = (char**)envp,
    });

    SECTION("Get node type")
    {
        REQUIRE(provider.getNodeType(Path::parse("key")) == ConfigProvider::NodeType::Value);
        REQUIRE(provider.getNodeType(Path::parse("invalid")) == ConfigProvider::NodeType::Null);
        REQUIRE(provider.getNodeType(Path::parse("simpleObj")) == ConfigProvider::NodeType::Map);
        REQUIRE(provider.getNodeType(Path::parse("simpleObj.key1")) == ConfigProvider::NodeType::Value);
        REQUIRE(provider.getNodeType(Path::parse("list")) == ConfigProvider::NodeType::List);
        REQUIRE(provider.getNodeType(Path::parse("list.0")) == ConfigProvider::NodeType::Map);
        REQUIRE(provider.getNodeType(Path::parse("list.0.item1")) == ConfigProvider::NodeType::Value);
    }

    SECTION("Get key value")
    {
        REQUIRE(provider.getValue(Path::parse("key")) == "value");
        REQUIRE(provider.getValue(Path::parse("Key")) == "value");
        REQUIRE(provider.getValue(Path::parse("invalid")) == std::nullopt);
        REQUIRE(provider.getValue(Path::parse("simpleObj")) == std::nullopt);
        REQUIRE(provider.getValue(Path::parse("simpleObj.key1")) == "val1");
        REQUIRE(provider.getValue(Path::parse("list")) == std::nullopt);
        REQUIRE(provider.getValue(Path::parse("list.0")) == std::nullopt);
        REQUIRE(provider.getValue(Path::parse("list.0.item1")) == "itemValue1");
    }

    SECTION("Get list info")
    {
        REQUIRE(provider.getListInfo(Path::parse("key")) == std::nullopt);
        REQUIRE(provider.getListInfo(Path::parse("list"))->itemsCount == 2);
        REQUIRE(provider.getListInfo(Path::parse("list.0")) == std::nullopt);
    }

    SECTION("Get list")
    {
        auto ctx = makeNNShared<Context>(Context {
            .configProviders = { makeNNShared<EnvConfigProvider>(EnvConfigProvider::Opts {
                .prefix = "SIGNER_",
                .envp = (char**)envp,
            }) },
        });
        ConfigNode n(ctx);
        auto l = n["list"].reqList();
        REQUIRE(l.size() == 2);
    }
}

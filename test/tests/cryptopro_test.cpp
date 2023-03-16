// clazy:excludeall=non-pod-global-static

#include <test/catch.hpp>
#include <test/tools.h>

#include <lib/core/config.h>
#include <lib/crypto/cryptopro/provider.h>
#include <lib/crypto/digest.h>
#include <lib/crypto/signer.h>

using namespace std;
using namespace Catch;

static const QString STORE = "HDIMAGE";
static const QString KEY_ALIAS = "test";

Core::Config createConfig()
{
    Core::Config config;
    config["keystore"] = STORE;

    QList<QVariant> keys;

    Core::Config key;
    key["name"] = KEY_ALIAS;
    key["pin"] = "123456";

    keys.append(key);

    config["keys"] = keys;

    return config;
}

TEST_CASE("Calc hash", "[cryptopro]")
{
    auto config = createConfig();
    auto data = readResource("smev3_data.xml");
    auto digest = Crypto::CryptoPro::Provider(config).getDigest();

    SECTION("GOST 3411-2012-256")
    {
        auto hash = digest->calc(Crypto::Digest::Algorithm::GOST_3411_2012_256, data);
        REQUIRE(hash.size() == 32);
    }

    SECTION("GOST 3411-2012-512")
    {
        auto hash = digest->calc(Crypto::Digest::Algorithm::GOST_3411_2012_512, data);
        REQUIRE(hash.size() == 64);
    }

    //    SECTION("GOST 3411-94")
    //    {
    //        auto hash = digest->calc(Crypto::Digest::Algorithm::GOST_3411_94, data);
    //        REQUIRE(hash.size() == 32);
    //    }
}

TEST_CASE("Sign", "[cryptopro]")
{
    auto config = createConfig();
    auto data = readResource("smev3_data.xml");
    auto signer = Crypto::CryptoPro::Provider(config).getSigner();

    SECTION("sign data with private key alias test")
    {
        auto signature = signer->sign(data, KEY_ALIAS);
        REQUIRE(signature.size() == 64);
    }

    SECTION("verify signature")
    {
        auto signature = signer->sign(data, KEY_ALIAS);
        bool result = signer->verify(data, signature, KEY_ALIAS);
        REQUIRE(result);
    }
}

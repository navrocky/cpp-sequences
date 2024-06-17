// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>
#include <test/tools.h>

#include <lib/core/config.h>
#include <lib/core/context.h>
#include <lib/core/exception.h>
#include <lib/crypto/cert_info_fetcher.h>
#include <lib/crypto/cms_signer.h>
#include <lib/crypto/digest.h>
#include <lib/crypto/openssl/provider.h>
#include <lib/crypto/signer.h>

#include "../mocks/mocked_crypto.h"

using namespace std;
using namespace Catch;

static const QString requestId = "1";
static const QString KEY_ALIAS_RSA_2048 = "test_rsa_2048";
static const QString KEY_ALIAS_RSA_4096 = "test_rsa_4096";
static const QString KEY_ALIAS_GOST_256 = "test_gost12_256";
static const QString KEY_ALIAS_GOST_512 = "test_gost12_512";

namespace {
Crypto::ProviderOpts createProviderOpts()
{
    QMap<QString, QVariant> config;
    config["keysDir"] = getResourceFilePath("keys");

    Crypto::ProviderOpts opts = {
        .config = Core::ConfigNode(config, QStringList() << "openssl"),
        .keyContainerProvider = std::make_shared<MockedKeyContainerProvider>(),
    };

    return opts;
}

static auto ctx = std::make_shared<Context>();
}

TEST_CASE("OpenSSL: Calc hash", "[openssl]")
{
    auto opts = createProviderOpts();
    auto data = readResource("smev3_data.xml");
    auto digest = Crypto::OpenSSL::Provider(opts).getDigest();

    SECTION("GOST 3411-2012-256")
    {
        auto hash = digest->calc(ctx, Crypto::Digest::Algorithm::GOST_3411_2012_256, data);
        REQUIRE(hash.size() == 32);
    }

    SECTION("GOST 3411-2012-512")
    {
        auto hash = digest->calc(ctx, Crypto::Digest::Algorithm::GOST_3411_2012_512, data);
        REQUIRE(hash.size() == 64);
    }
}

TEST_CASE("OpenSSL: Sign RAW", "[openssl]")
{
    auto opts = createProviderOpts();
    auto signer = Crypto::OpenSSL::Provider(opts).getSigner();
    auto data = readResource("smev3_data.xml");

    auto test = [&](const char* sectionName, int signatureSize, const QString& keyAlias) {
        SECTION(sectionName)
        {
            SECTION("Sign data with private key alias test")
            {
                auto signature = signer->sign(ctx, data, keyAlias);
                REQUIRE(signature.size() == signatureSize);
            }

            SECTION("Verify signature")
            {
                auto signature = signer->sign(ctx, data, keyAlias);
                bool result = signer->verify(ctx, data, signature, keyAlias);
                REQUIRE(result);
            }
        }
    };

    test("RSA-2048", 256, KEY_ALIAS_RSA_2048);
    test("RSA-4096", 512, KEY_ALIAS_RSA_4096);
    test("GOST 2012-256", 64, KEY_ALIAS_GOST_256);
    test("GOST 2012-512", 128, KEY_ALIAS_GOST_512);
}

TEST_CASE("OpenSSL: Sign CMS", "[openssl]")
{
    auto opts = createProviderOpts();
    auto signer = Crypto::OpenSSL::Provider(opts).getCMSSigner();
    auto data = readResource("smev3_data.xml");

    auto test = [&](const char* sectionName, int signatureSize, const QString& keyAlias) {
        SECTION(sectionName)
        {
            SECTION("Sign data with private key alias test")
            {
                auto signature = signer->sign(ctx, data, keyAlias);
                REQUIRE(signature.size() == signatureSize);
            }

            SECTION("Verify signature")
            {
                auto signature = signer->sign(ctx, data, keyAlias);
                bool result = signer->verify(ctx, data, signature, keyAlias);
                REQUIRE(result);
            }
        }
    };

    test("GOST 2012-256", 1031, KEY_ALIAS_GOST_256);
    test("GOST 2012-512", 1262, KEY_ALIAS_GOST_512);
    test("RSA-2048", 1610, KEY_ALIAS_RSA_2048);
    test("RSA-4096", 2378, KEY_ALIAS_RSA_4096);
}

TEST_CASE("OpenSSL: Get certificate info", "[openssl]")
{
    auto opts = createProviderOpts();
    auto infoFetcher = Crypto::OpenSSL::Provider(opts).getCertInfoFetcher();
    auto certInfo = infoFetcher->get(ctx, KEY_ALIAS_GOST_256);
    REQUIRE(certInfo.body.size() == 493);
    REQUIRE(certInfo.signatureAlgOid == "1.2.643.7.1.1.3.2");
    REQUIRE(certInfo.subject == "AU, Some-State, Internet Widgits Pty Ltd");
    REQUIRE(certInfo.issuer == "AU, Some-State, Internet Widgits Pty Ltd");
    REQUIRE(certInfo.serial.toHex() == "7c05304740ff3c170afc9b108d62bdc16f624ad0");
}

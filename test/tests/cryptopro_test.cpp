// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>
#include <test/tools.h>

#include <lib/core/config.h>
#include <lib/core/context.h>
#include <lib/core/exception.h>
#include <lib/crypto/cert_info_fetcher.h>
#include <lib/crypto/cms_signer.h>
#include <lib/crypto/cryptopro/provider.h>
#include <lib/crypto/digest.h>
#include <lib/crypto/signer.h>

#include "../mocks/mocked_crypto.h"

using namespace std;
using namespace Catch;

static const QString STORE = "HDIMAGE";
static const QString KEY_ALIAS_GOST_256 = "test_gost12_256";
static const QString CERT_ALIAS_GOST_256_IN_STORE = "test_gost12_256_in_store";
static const QString KEY_ALIAS_GOST_512 = "test_gost12_512";
static const QString KEY_ALIAS_RSA_2048 = "test_rsa_2048";
static const QString KEY_ALIAS_RSA_4096 = "test_rsa_4096";
static const QString requestId = "1";

namespace {
static auto ctx = std::make_shared<Context>();

Crypto::ProviderOpts createConfig()
{
    QMap<QString, QVariant> config;
    config["keyStore"] = STORE;

    QList<QVariant> keys;

    auto createKey = [&](const QString& keyAlias) {
        QMap<QString, QVariant> key;
        key["name"] = keyAlias;
        key["pin"] = "123456";
        key["type"] = "signature";
        keys.append(key);
    };

    createKey(KEY_ALIAS_GOST_256);
    createKey(KEY_ALIAS_GOST_512);
    createKey(KEY_ALIAS_RSA_2048);
    createKey(KEY_ALIAS_RSA_4096);

    config["keys"] = keys;

    QList<QVariant> certs;

    QMap<QString, QVariant> cert;
    cert["name"] = CERT_ALIAS_GOST_256_IN_STORE;
    cert["serial"] = "7C05304740FF3C170AFC9B108D62BDC16F624AD0";
    certs.append(cert);

    QMap<QString, QVariant> certStore;
    certStore["name"] = "my";
    certStore["type"] = "user";
    certStore["certs"] = certs;

    config["certStore"] = certStore;

    return Crypto::ProviderOpts { .config = Core::ConfigNode(config),
        .keyContainerProvider = std::make_shared<MockedKeyContainerProvider>() };
}
}

TEST_CASE("CPCSP: Calc hash", "[cryptopro]")
{
    auto config = createConfig();
    auto data = readResource("smev3_data.xml");
    auto digest = Crypto::CryptoPro::Provider(config).getDigest();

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

TEST_CASE("CPCSP: Sign RAW", "[cryptopro]")
{
    auto config = createConfig();
    auto signer = Crypto::CryptoPro::Provider(config).getSigner();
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

    test("GOST 2012-256", 64, KEY_ALIAS_GOST_256);
    test("GOST 2012-512", 128, KEY_ALIAS_GOST_512);
    test("RSA-2048", 256, KEY_ALIAS_RSA_2048);
    test("RSA-4096", 512, KEY_ALIAS_RSA_4096);
}

TEST_CASE("CPCSP: Sign CMS", "[cryptopro]")
{
    auto config = createConfig();
    auto signer = Crypto::CryptoPro::Provider(config).getCMSSigner();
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

    test("GOST 2012-256", 1072, KEY_ALIAS_GOST_256);
    test("GOST 2012-512", 1334, KEY_ALIAS_GOST_512);
    test("RSA-2048", 1356, KEY_ALIAS_RSA_2048);
    test("RSA-4096", 2124, KEY_ALIAS_RSA_4096);
}

TEST_CASE("CPCSP: Get certificate body", "[cryptopro]")
{
    QString requestId = "1";
    auto config = createConfig();
    auto infoFetcher = Crypto::CryptoPro::Provider(config).getCertInfoFetcher();
    auto certInfo = infoFetcher->get(ctx, KEY_ALIAS_GOST_256);
    REQUIRE(certInfo.body.size() == 493);
    REQUIRE(certInfo.subject == "AU, Some-State, Internet Widgits Pty Ltd");
    REQUIRE(certInfo.issuer == "AU, Some-State, Internet Widgits Pty Ltd");
    REQUIRE(certInfo.signatureAlgOid == "1.2.643.7.1.1.3.2");
    REQUIRE(certInfo.serial.toHex() == "7c05304740ff3c170afc9b108d62bdc16f624ad0");

    auto certInfo2 = infoFetcher->get(ctx, CERT_ALIAS_GOST_256_IN_STORE);
    REQUIRE(certInfo2 == certInfo);
}

TEST_CASE("CPCSP: Verify signature with cert from cert store", "[cryptopro]")
{
    auto config = createConfig();
    auto signer = Crypto::CryptoPro::Provider(config).getSigner();
    auto data = readResource("smev3_data.xml");
    auto signature = signer->sign(ctx, data, KEY_ALIAS_GOST_256);
    REQUIRE(signer->verify(ctx, data, signature, CERT_ALIAS_GOST_256_IN_STORE));
}

// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <QNetworkAccessManager>

#include <test/tools.h>

#include <lib/core/context.h>
#include <lib/core/exception.h>
#include <lib/crypto/cert_info_fetcher.h>
#include <lib/crypto/cms_signer.h>
#include <lib/crypto/cryptopro/provider.h>
#include <lib/crypto/digest.h>
#include <lib/crypto/openssl/provider.h>
#include <lib/crypto/signer.h>
#include <lib/telemetry/stub/metrics/provider.h>

#include "../mocks/mocked_crypto.h"
#include "../mocks/test_module.h"

using namespace std;
using namespace Catch;

static const QString STORE = "HDIMAGE";
static const QString KEY_ALIAS_GOST_256 = "test_gost12_256";

namespace {
Config::ConfigNode createSSLConfig()
{
    QMap<QString, QVariant> config;
    config["keysDir"] = getResourceFilePath("keys");
    return createConfigNode(config);
}

Config::ConfigNode createCPConfig()
{
    QMap<QString, QVariant> config;
    config["keyStore"] = STORE;

    QList<QVariant> keys;

    QMap<QString, QVariant> key;
    key["name"] = KEY_ALIAS_GOST_256;
    key["pin"] = "123456";
    key["type"] = "signature";
    keys.append(key);

    config["keys"] = keys;
    return createConfigNode(config);
}

static auto ctx = std::make_shared<Context>();

}

TEST_CASE("OpenSSL vs CryptoPro", "[sslvscsp]")
{
    auto sslConfig = createSSLConfig();
    auto cpConfig = createCPConfig();
    auto data = readResource("smev3_data.xml");
    auto metricsProvider = TestModule().metricsProvider();

    Crypto::ProviderOpts sslOpts = {
        .config = sslConfig,
        .keyContainerProvider = makeNNShared<MockedKeyContainerProvider>(),
    };

    Crypto::ProviderOpts cpOpts = {
        .config = cpConfig,
        .keyContainerProvider = makeNNShared<MockedKeyContainerProvider>(),
    };
    Crypto::CryptoPro::Provider::Opts cpOwnOpts = {
        .networkAccessManager = makeNNShared<QNetworkAccessManager>(),
        .metricsProvider = metricsProvider,
    };

    SECTION("Info")
    {
        auto sslFetcher = Crypto::OpenSSL::Provider(sslOpts).getCertInfoFetcher();
        auto cpFetcher = Crypto::CryptoPro::Provider(cpOpts, cpOwnOpts).getCertInfoFetcher();

        auto sslInfo = sslFetcher->get(ctx, KEY_ALIAS_GOST_256);
        auto cpInfo = cpFetcher->get(ctx, KEY_ALIAS_GOST_256);
        REQUIRE(sslInfo.body.toStdString() == cpInfo.body.toStdString());
        REQUIRE(sslInfo.notAfter == cpInfo.notAfter);
        REQUIRE(sslInfo.notBefore == cpInfo.notBefore);
        REQUIRE(sslInfo.serial == cpInfo.serial);

        // FIXME: отключено полное сравнение, из за того, что в openssl пока не поддерживается часть полей информации
        // REQUIRE(sslInfo == cpInfo);
    }

    SECTION("Hash")
    {
        auto sslDigest = Crypto::OpenSSL::Provider(sslOpts).getDigest();
        auto cpDigest = Crypto::CryptoPro::Provider(cpOpts, cpOwnOpts).getDigest();

        auto sslHash = sslDigest->calc(ctx, Crypto::Digest::Algorithm::GOST_3411_2012_256, data);
        auto cpHash = cpDigest->calc(ctx, Crypto::Digest::Algorithm::GOST_3411_2012_256, data);
        REQUIRE(sslHash == cpHash);
    }

    SECTION("Raw")
    {
        auto sslSigner = Crypto::OpenSSL::Provider(sslOpts).getSigner();
        auto cpSigner = Crypto::CryptoPro::Provider(cpOpts, cpOwnOpts).getSigner();

        auto sslSignature = sslSigner->sign(ctx, data, KEY_ALIAS_GOST_256);
        auto cpSignature = cpSigner->sign(ctx, data, KEY_ALIAS_GOST_256);

        REQUIRE(sslSigner->verify(ctx, data, cpSignature, KEY_ALIAS_GOST_256));
        REQUIRE(cpSigner->verify(ctx, data, sslSignature, KEY_ALIAS_GOST_256));
    }

    SECTION("CMS")
    {
        auto sslSigner = Crypto::OpenSSL::Provider(sslOpts).getCMSSigner();
        auto cpSigner = Crypto::CryptoPro::Provider(cpOpts, cpOwnOpts).getCMSSigner();

        auto sslSignature = sslSigner->sign(ctx, data, KEY_ALIAS_GOST_256);
        auto cpSignature = cpSigner->sign(ctx, data, KEY_ALIAS_GOST_256);

        REQUIRE(cpSigner->verify(ctx, data, sslSignature, KEY_ALIAS_GOST_256));
        REQUIRE(sslSigner->verify(ctx, data, cpSignature, KEY_ALIAS_GOST_256));
    }
}

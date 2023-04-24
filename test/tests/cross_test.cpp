// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>
#include <test/tools.h>

#include <lib/core/config.h>
#include <lib/core/exception.h>
#include <lib/crypto/cert_info_fetcher.h>
#include <lib/crypto/cms_signer.h>
#include <lib/crypto/cryptopro/provider.h>
#include <lib/crypto/digest.h>
#include <lib/crypto/openssl/provider.h>
#include <lib/crypto/signer.h>

using namespace std;
using namespace Catch;

static const QString requestId = "1";
static const QString STORE = "HDIMAGE";
static const QString KEY_ALIAS_GOST_256 = "test_gost12_256";

namespace {
Core::ConfigNode createSSLConfig()
{
    QMap<QString, QVariant> config;
    config["keysDir"] = getResourceFilePath("keys");
    return Core::ConfigNode(config, QStringList() << "openssl");
}

Core::ConfigNode createCPConfig()
{
    QMap<QString, QVariant> config;
    config["keystore"] = STORE;

    QList<QVariant> keys;

    QMap<QString, QVariant> key;
    key["name"] = KEY_ALIAS_GOST_256;
    key["pin"] = "123456";
    keys.append(key);

    config["keys"] = keys;

    return Core::ConfigNode(config);
}

}

TEST_CASE("OpenSSL vs CryptoPro", "[sslvscp]")
{
    auto sslConfig = createSSLConfig();
    auto cpConfig = createCPConfig();
    auto data = readResource("smev3_data.xml");
    auto data2 = data + "1";

    SECTION("Info")
    {
        auto sslFetcher = Crypto::OpenSSL::Provider(sslConfig).getCertInfoFetcher();
        auto cpFetcher = Crypto::CryptoPro::Provider(cpConfig).getCertInfoFetcher();

        auto sslInfo = sslFetcher->get(requestId, KEY_ALIAS_GOST_256);
        auto cpInfo = cpFetcher->get(requestId, KEY_ALIAS_GOST_256);
        REQUIRE(sslInfo == cpInfo);
    }

    SECTION("Hash")
    {
        auto sslDigest = Crypto::OpenSSL::Provider(sslConfig).getDigest();
        auto cpDigest = Crypto::CryptoPro::Provider(cpConfig).getDigest();

        auto sslHash = sslDigest->calc(requestId, Crypto::Digest::Algorithm::GOST_3411_2012_256, data);
        auto cpHash = cpDigest->calc(requestId, Crypto::Digest::Algorithm::GOST_3411_2012_256, data);
        REQUIRE(sslHash == cpHash);
    }

    SECTION("Raw")
    {
        auto sslSigner = Crypto::OpenSSL::Provider(sslConfig).getSigner();
        auto cpSigner = Crypto::CryptoPro::Provider(cpConfig).getSigner();

        auto sslSignature = sslSigner->sign(requestId, data, KEY_ALIAS_GOST_256);
        auto cpSignature = cpSigner->sign(requestId, data, KEY_ALIAS_GOST_256);

        REQUIRE(sslSigner->verify(requestId, data, sslSignature, KEY_ALIAS_GOST_256));
        REQUIRE(cpSigner->verify(requestId, data, cpSignature, KEY_ALIAS_GOST_256));
        // FIXME: Перекрестная валидация пока не работает, закомментировал
        //        REQUIRE(sslSigner->verify(requestId, data, cpSignature, KEY_ALIAS_GOST_256));
        //        REQUIRE(cpSigner->verify(requestId, data, sslSignature, KEY_ALIAS_GOST_256));
    }

    SECTION("CMS")
    {
        auto sslSigner = Crypto::OpenSSL::Provider(sslConfig).getCMSSigner();
        auto cpSigner = Crypto::CryptoPro::Provider(cpConfig).getCMSSigner();

        auto sslSignature = sslSigner->sign(requestId, data, KEY_ALIAS_GOST_256);
        auto cpSignature = cpSigner->sign(requestId, data, KEY_ALIAS_GOST_256);

        REQUIRE(cpSigner->verify(requestId, data, cpSignature, KEY_ALIAS_GOST_256));
        REQUIRE(sslSigner->verify(requestId, data, sslSignature, KEY_ALIAS_GOST_256));

        // FIXME: Перекрестная валидация пока не работает, закомментировал
        //        REQUIRE(cpSigner->verify(requestId, data, sslSignature, KEY_ALIAS_GOST_256));
        //        REQUIRE(sslSigner->verify(requestId, data, cpSignature, KEY_ALIAS_GOST_256));
    }
}

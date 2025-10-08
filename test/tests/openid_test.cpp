// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <QCoreApplication>

#include <lib/crypto/key_containers.h>
#include <lib/key_containers/key_containers.h>
#include <lib/openid/client.h>
#include <lib/openid/configuration_service.h>
#include <lib/openid/jwt_token.h>
#include <lib/openid/jwt_token_validator.h>
#include <lib/test/await.h>

#if defined(USE_OPENSSL)
#include <lib/crypto/openssl/provider.h>
#elif defined(USE_CRYPTOPRO)
#include <lib/crypto/cryptopro/provider.h>
#endif

#include "../mocks/mocked_crypto.h"
#include "../mocks/mocked_http_server.h"
#include "../mocks/test_module.h"
#include "../tools.h"

using namespace std;
using namespace OpenId;

namespace {
static auto ctx = std::make_shared<Context>();

#if defined(USE_OPENSSL)
Config::ConfigNode createConfig()
{
    QMap<QString, QVariant> config;
    config["keysDir"] = getResourceFilePath("keys");
    return createConfigNode(config);
}
#elif defined(USE_CRYPTOPRO)
Config::ConfigNode createConfig()
{
    QMap<QString, QVariant> config;
    config["keyStore"] = "";

    QList<QVariant> keys;
    config["keys"] = keys;

    return createConfigNode(config);
}
#endif

#if defined(USE_OPENSSL) || defined(USE_CRYPTOPRO)
Crypto::ProviderOpts createProviderOpts()
{
    return Crypto::ProviderOpts {
        .config = createConfig(),
        .keyContainerProvider = makeNNShared<MockedKeyContainerProvider>(),
    };
}
#endif

void configureOpenIdMocks(MockedHttpServer& mockServer)
{
    auto port = mockServer.getConfig().port;
    mockServer.mock(matchRequestRx("GET", "openid-configuration$"), [port](HttpDataPtr data) {
        auto conf = QString::fromUtf8(readResource("openid/openid_configuration.json"));
        conf.replace(":8080", QString(":%1").arg(port));
        data->response->setStatus(HttpStatus::Ok, conf, "application/json");
        return QtPromise::resolve(data);
    });
    mockServer.mock(matchRequestRx("GET", "certs$"), [](HttpDataPtr data) {
        data->response->setStatus(HttpStatus::Ok, readResource("openid/jwks_certs.json"), "application/json");
        return QtPromise::resolve(data);
    });
}

QString getConfUrl(int port)
{
    return QString("http://localhost:%1/realms/signer/.well-known/openid-configuration").arg(port);
}

QString getKeysUrl(int port)
{
    return QString("http://localhost:%1/realms/signer/protocol/openid-connect/certs").arg(port);
}

}

TEST_CASE("JWT token", "[openid]")
{
    SECTION("Keycloak JWT")
    {
        auto testToken = QString::fromUtf8(readResource("openid/access_token.jwt")).trimmed();

        auto jwtToken = OpenId::JwtToken::fromString(testToken);
        auto p = OpenId::JwtTokenPayload::fromVariant(jwtToken->getPayloadMap());
        REQUIRE(p.subject.toStdString() == "54bce20c-74a7-4bbd-a5f9-aafa21c897c0");
        REQUIRE(p.issuedAt.toString(Qt::ISODate).toStdString() == "2024-09-19T10:17:15Z");
        REQUIRE(p.expiredAt.toString(Qt::ISODate).toStdString() == "2044-09-14T10:17:07Z");
    }
    SECTION("Admin JWT")
    {
        auto testToken = QString::fromUtf8(readResource("openid/admin_access_token.jwt")).trimmed();

        auto jwtToken = OpenId::JwtToken::fromString(testToken);
        auto p = OpenId::JwtTokenPayload::fromVariant(jwtToken->getPayloadMap());
        REQUIRE((p.groups >> joinToString(",")).toStdString() == "key_group_9823bc3658c148c28c439092043f0a1d");
    }
}

TEST_CASE("Get configuration", "[openid]")
{
    int argc = 0;
    QCoreApplication app(argc, nullptr);
    OpenId::HttpClient client(
        OpenId::HttpClient::Opts { .networkAccessManager = makeNNShared<QNetworkAccessManager>() });

    int port = 8123;
    auto confUrl = getConfUrl(port);
    auto keysUrl = getKeysUrl(port);

    MockedHttpServer m({ .port = port });
    configureOpenIdMocks(m);
    m.listen();

    auto conf = await(client.getConfiguration(ctx, confUrl));
    REQUIRE(conf->jwksUri.toStdString() == keysUrl.toStdString());

    auto keys = await(client.getKeys(ctx, conf->jwksUri));
    REQUIRE(!keys.empty());
}

#if defined(USE_OPENSSL) || defined(USE_CRYPTOPRO)
TEST_CASE("JWT validator", "[openid]")
{
    int argc = 0;
    QCoreApplication app(argc, nullptr);

    int port = 8123;
    MockedHttpServer m({ .port = port });
    configureOpenIdMocks(m);
    m.listen();
    TestModule testModule;

    auto client = makeNNShared<OpenId::HttpClient>(
        OpenId::HttpClient::Opts { .networkAccessManager = makeNNShared<QNetworkAccessManager>() });

    auto confService = makeNNShared<ConfigurationServiceImpl>(ConfigurationServiceImpl::Opts {
        .configurationUrl = getConfUrl(port),
        .client = client,
    });

#ifdef USE_OPENSSL
    auto provider = makeNNShared<Crypto::OpenSSL::Provider>(createProviderOpts());
#else
    auto provider = makeNNShared<Crypto::CryptoPro::Provider>(createProviderOpts(),
        Crypto::CryptoPro::Provider::Opts {
            .networkAccessManager = makeNNShared<QNetworkAccessManager>(),
            .metricsProvider = testModule.metricsProvider(),
        });
#endif

    OpenId::JwtTokenValidator validator(JwtTokenValidator::Opts {
        .configurationService = confService,
        .cryptoProvider = provider,
    });

    auto testToken = QString::fromUtf8(readResource("openid/access_token.jwt")).trimmed();

    auto jwtToken = OpenId::JwtToken::fromString(testToken);

    auto result = await(validator.validate(ctx, jwtToken));

    REQUIRE(result.isSucceess());
}
#endif

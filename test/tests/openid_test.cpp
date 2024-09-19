// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <QCoreApplication>

#include <lib/crypto/key_containers.h>
#include <lib/key_containers/key_containers.h>
#include <lib/openid/http_client.h>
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
#include "../tools.h"

using namespace std;

namespace {
static auto ctx = std::make_shared<Context>();

#ifdef USE_OPENSSL
Core::ConfigNode createConfig()
{
    QMap<QString, QVariant> config;
    config["keysDir"] = getResourceFilePath("keys");
    return Core::ConfigNode(config, QStringList() << "openssl");
}
#else
Core::ConfigNode createConfig()
{
    QMap<QString, QVariant> config;
    config["keyStore"] = "";

    QList<QVariant> keys;
    config["keys"] = keys;

    return Core::ConfigNode(config);
}
#endif

Crypto::ProviderOpts createProviderOpts()
{
    return Crypto::ProviderOpts {
        .config = createConfig(),
        .keyContainerProvider = std::make_shared<MockedKeyContainerProvider>(),
    };
}

}

TEST_CASE("JWT token", "[openid]")
{
    auto testToken = QString::fromUtf8(readResource("openid/access_token.jwt")).trimmed();

    auto jwtToken = OpenId::JwtToken::fromString(testToken);
    auto p = OpenId::JwtTokenPayload::fromVariant(jwtToken->getPayloadMap());
    REQUIRE(p.subject.toStdString() == "54bce20c-74a7-4bbd-a5f9-aafa21c897c0");
    REQUIRE(p.issuedAt.toString(Qt::ISODate).toStdString() == "2024-09-19T13:17:15");
    REQUIRE(p.expiredAt.toString(Qt::ISODate).toStdString() == "2044-09-14T13:17:07");
}

TEST_CASE("Get configuration", "[openid]")
{
    int argc = 0;
    QCoreApplication app(argc, nullptr);
    OpenId::HttpClient client("http://localhost:8080/realms/signer/.well-known/openid-configuration");

    auto conf = await(client.getConfiguration());
    REQUIRE(conf.jwksUri.toStdString() == "http://localhost:8080/realms/signer/protocol/openid-connect/certs");

    auto keys = await(client.getKeys(conf));
    REQUIRE(!keys.empty());
}

#if defined(USE_OPENSSL) || defined(USE_CRYPTOPRO)
TEST_CASE("JWT validator", "[openid]")
{
    int argc = 0;
    QCoreApplication app(argc, nullptr);

    int port = 8123;

    MockedHttpServer m({ .port = port });
    m.mock(matchRequestRx("GET", "openid-configuration$"), [port](HttpDataPtr data) {
        auto conf = QString::fromUtf8(readResource("openid/openid_configuration.json"));
        conf.replace(":8080", QString(":%1").arg(port));
        data->response->setStatus(HttpStatus::Ok, conf, "application/json");
        return QtPromise::resolve(data);
    });
    m.mock(matchRequestRx("GET", "certs$"), [](HttpDataPtr data) {
        data->response->setStatus(HttpStatus::Ok, readResource("openid/jwks_certs.json"), "application/json");
        return QtPromise::resolve(data);
    });
    m.listen();

    auto client = make_shared<OpenId::HttpClient>(
        QString("http://localhost:%1/realms/signer/.well-known/openid-configuration").arg(port));

#ifdef USE_OPENSSL
    auto provider = std::make_shared<Crypto::OpenSSL::Provider>(createProviderOpts());
#else
    auto provider = std::make_shared<Crypto::CryptoPro::Provider>(createProviderOpts());
#endif

    OpenId::JwtTokenValidator validator({
        .client = client,
        .cryptoProvider = provider,
    });

    auto testToken = QString::fromUtf8(readResource("openid/access_token.jwt")).trimmed();

    auto jwtToken = OpenId::JwtToken::fromString(testToken);

    auto result = await(validator.validate(ctx, jwtToken));

    REQUIRE(result.isSucceess());
}
#endif

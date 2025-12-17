// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>
#include <lib/notarius/definitions.h>
#include <lib/notarius/service.h>
#include <proto/api.pb.h>

#include "../mocks/test_module.h"
#include "../tools.h"

#if defined(USE_CRYPTOPRO)
#include <lib/crypto/cryptopro/provider.h>
#elif defined(USE_OPENSSL)
#include <lib/crypto/openssl/provider.h>
#endif

using namespace Catch;

namespace {

#if defined(USE_CRYPTOPRO)
Config::ConfigNode createConfig()
{
    QMap<QString, QVariant> config;
    config["keyStore"] = "";

    QList<QVariant> keys;
    QMap<QString, QVariant> key;
    key["name"] = "test_gost12_256";
    key["pin"] = "123456";
    key["alias"] = "ef078373-cea8-4b72-8f78-dbd5ec403ea0";
    keys.append(key);
    config["keys"] = keys;

    return createConfigNode(config);
}
#elif defined(USE_OPENSSL)
Config::ConfigNode createConfig()
{
    QMap<QString, QVariant> config;
    config["keysDir"] = getResourceFilePath("keys");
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

struct Configuration {
    ContextPtr ctx;
    Notarius::ServiceNNPtr service;
};

Configuration createConfiguration()
{
    TestModule m;

#if defined(USE_CRYPTOPRO)
    auto cryptoProvider = makeNNShared<Crypto::CryptoPro::Provider>(createProviderOpts(),
                                                                    Crypto::CryptoPro::Provider::Opts {
                                                                        .metricsProvider = m.metricsProvider(),
                                                                    });
#elif defined(USE_OPENSSL)
    auto cryptoProvider = makeNNShared<Crypto::OpenSSL::Provider>(createProviderOpts());
#endif

    return {
        .ctx = std::make_shared<Context>(Context {
            .internalCall = true,
        }),
        .service = makeNNShared<Notarius::Service>(Notarius::Service::Opts {
            .cryptoProvider = cryptoProvider,
            .auditLog = m.auditLog(),
            .twoFactorService = m.twoFactorService().as_nullable(),
            .keyContainersService = m.keyContainersService(),
            .signMetricsService = m.signMetricService(),
        }),
    };
}

#endif

}

#if defined(USE_OPENSSL) || defined(USE_CRYPTOPRO)
TEST_CASE("Verify with example", "[notarius]")
{
    auto c = createConfiguration();

    auto request = readResource("notarius_verify_request.dat");
    auto expectedResponse = readResource("notarius_verify_response.dat");
    auto response = c.service->verify(c.ctx, request);

    REQUIRE(response == expectedResponse);
}

TEST_CASE("Real sign request sample", "[notarius]")
{
    auto c = createConfiguration();
    auto request = readResource("notarius_sign_request1.dat");
    auto res = c.service->sign(c.ctx, request);
    REQUIRE(!res.isEmpty());
}

#endif

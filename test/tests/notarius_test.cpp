// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>
#include <lib/notarius/service.h>
#include <proto/api.pb.h>

#include "../mocks/test_module.h"
#include "../tools.h"

#if defined(USE_OPENSSL)
#include <lib/crypto/openssl/provider.h>
#elif defined(USE_CRYPTOPRO)
#include <lib/crypto/cryptopro/provider.h>
#endif

namespace {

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

}

#if defined(USE_OPENSSL) || defined(USE_CRYPTOPRO)
TEST_CASE("Verify with example", "[notarius]")
{
    TestModule m;

#if defined(USE_OPENSSL)
    auto cryptoProvider = makeNNShared<Crypto::OpenSSL::Provider>(createProviderOpts());
#elif defined(USE_CRYPTOPRO)
    auto cryptoProvider = makeNNShared<Crypto::CryptoPro::Provider>(createProviderOpts(),
        Crypto::CryptoPro::Provider::Opts {
            .metricsProvider = m.metricsProvider(),
        });
#endif

    Notarius::Service service(Notarius::Service::Opts {
        .cryptoProvider = cryptoProvider,
        .auditLog = m.auditLog(),
        .twoFactorService = m.twoFactorService().as_nullable(),
        .keyContainersService = m.keyContainersService(),
        .signMetricsService = m.signMetricService(),
    });

    auto ctx = std::make_shared<Context>();
    auto request = readResource("notarius_verify_request.dat");
    auto expectedResponse = readResource("notarius_verify_response.dat");
    auto response = service.verify(ctx, request);

    REQUIRE(response == expectedResponse);
}

#endif

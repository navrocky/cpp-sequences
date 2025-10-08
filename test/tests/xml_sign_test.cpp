// clazy:excludeall=non-pod-global-static

#include <QDebug>
#include <QFile>
#include <QNetworkAccessManager>

#include <lib/3rdparty/catch/catch.hpp>
#include <lib/config/qvariant_config_provider.h>
#include <lib/core/context.h>
#include <lib/core/exception.h>
#include <lib/crypto/signer.h>
#include <lib/xml/smev3_signer.h>
#include <test/tools.h>

#if defined(USE_OPENSSL)
#include <lib/crypto/openssl/provider.h>
#elif defined(USE_CRYPTOPRO)
#include <lib/crypto/cryptopro/provider.h>
#endif

#include "../mocks/mocked_crypto.h"
#include "../mocks/test_module.h"

using namespace std;
using namespace Catch;

static auto ctx = std::make_shared<Context>();

Crypto::ProviderNNPtr createProvider()
{
    auto keyContainerProvider = makeNNShared<MockedKeyContainerProvider>();

#if defined(USE_OPENSSL)

    QMap<QString, QVariant> cfg = { { "keysDir", getResourceFilePath("keys") } };

    Crypto::ProviderOpts providerOpts = {
        .config = ::Config::ConfigNode(makeNNShared<Config::Context>(Config::Context {
            .configProviders = { makeNNShared<Config::QVariantConfigProvider>(cfg) },
        })),
        .keyContainerProvider = keyContainerProvider,
    };

    return makeNNShared<Crypto::OpenSSL::Provider>(providerOpts);

#elif defined(USE_CRYPTOPRO)

    QMap<QString, QVariant> config;
    config["keyStore"] = "HDIMAGE";

    QList<QVariant> keys;

    auto createKey = [&](const QString& keyAlias) {
        QMap<QString, QVariant> key;
        key["name"] = keyAlias;
        key["pin"] = "123456";
        keys.append(key);
    };

    createKey("test_gost12_256");

    config["keys"] = keys;
    config["checkCertValidity"] = false;

    Crypto::ProviderOpts providerOpts = {
        .config = createConfigNode(config),
        .keyContainerProvider = keyContainerProvider,
    };

    return makeNNShared<Crypto::CryptoPro::Provider>(providerOpts,
        Crypto::CryptoPro::Provider::Opts {
            .networkAccessManager = makeNNShared<QNetworkAccessManager>(),
            .metricsProvider = TestModule().metricsProvider(),
        });

#endif
    throw Core::InternalErrorException("<d2e19d3a> All supported cryptoproviders turned off");
}

TEST_CASE("Sign and verify XML", "[xml]")
{
    auto xml = readResource("smev3_data.xml");
    auto provider = createProvider();
    XML::Smev3Signer xmlSigner(provider);
    const char* cert = "test_gost12_256";

    auto signedXml = xmlSigner.sign(ctx, xml, "#SIGNED_BY_CALLER",
        "//*[local-name()=\"CallerInformationSystemSignature\"]", cert, XML::Signer::Algorithm::XMLDSigSmev);

    REQUIRE_NOTHROW(xmlSigner.verify(ctx, signedXml));
}

TEST_CASE("Verify sample XML", "[xml]")
{
    std::vector<QString> samples = { "FromJigner", "GetResponseRequestWithFilter", "GetRequestRequestWithFilter",
        "SendResponseResponse", "SendRequestResponse", "GetRequestResponsePersonalSignature",
        "SendRequestRequestPersonalSignature", "SendRequestRequestAttachFTP", /*"GetRequestResponseAttachMTOM",*/
        /*"GetRequestResponseAttachFTP",*/ "GetRequestRequestWithoutFilter", "SendRequestRequestAttachMTOM",
        "GetResponseRequestWithoutFilter", "SendRequestRequestNoAttach", "SendResponseRequestNoAttach", "AckRequest" };

    auto provider = createProvider();
    XML::Smev3Signer xmlSigner(provider);

    for (const auto& sample : samples) {
        SECTION(QString("Sample \"%1\"").arg(sample).toStdString())
        {
            auto xml = readResource("xml_sign/" + sample + ".xml");
            REQUIRE_NOTHROW(xmlSigner.verify(ctx, xml));
        }
    }
}

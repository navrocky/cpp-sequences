// clazy:excludeall=non-pod-global-static

#include <QDebug>
#include <QFile>

#include <lib/3rdparty/catch/catch.hpp>
#include <lib/core/context.h>
#include <lib/core/exception.h>
#include <test/tools.h>

#if defined(USE_OPENSSL)
#include <lib/crypto/openssl/provider.h>
#elif defined(USE_CRYPTOPRO)
#include <lib/crypto/cryptopro/provider.h>
#endif

#include <lib/crypto/signer.h>
#include <lib/xml/smev3_signer.h>

#include "../mocks/mocked_crypto.h"

using namespace std;
using namespace Catch;

static auto ctx = std::make_shared<Context>();

Crypto::ProviderPtr createProvider()
{
    auto keyContainerProvider = std::make_shared<MockedKeyContainerProvider>();

#if defined(USE_OPENSSL)

    QMap<QString, QVariant> cfg = { { "keysDir", getResourceFilePath("keys") } };

    Crypto::ProviderOpts providerOpts = {
        .config = Core::ConfigNode(cfg),
        .keyContainerProvider = keyContainerProvider,
    };

    return std::make_shared<Crypto::OpenSSL::Provider>(providerOpts);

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

    Crypto::ProviderOpts providerOpts = {
        .config = Core::ConfigNode(config),
        .keyContainerProvider = keyContainerProvider,
    };

    return std::make_shared<Crypto::CryptoPro::Provider>(providerOpts);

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

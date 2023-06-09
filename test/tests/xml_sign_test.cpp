// clazy:excludeall=non-pod-global-static

#include <QDebug>
#include <QFile>

#include <lib/3rdparty/catch/catch.hpp>
#include <test/tools.h>

// #include <lib/core/finalize.h>
#include <lib/crypto/openssl/provider.h>
#include <lib/crypto/signer.h>
#include <lib/xml/smev3_signer.h>

using namespace std;
using namespace Catch;

static const char* requestId = "1";

Crypto::ProviderPtr createProvider()
{
    QMap<QString, QVariant> cfg = { { "keysDir", getResourceFilePath("keys") } };
    auto providers = std::make_shared<Core::ConfigValueProviders>();
    return std::make_shared<Crypto::OpenSSL::Provider>(Core::ConfigNode(providers, cfg));
}

TEST_CASE("Sign and verify XML", "[xml]")
{
    auto xml = readResource("smev3_data.xml");
    auto provider = createProvider();
    XML::Smev3Signer xmlSigner(provider);
    const char* cert = "test_gost12_256";

    auto signedXml = xmlSigner.sign(requestId, xml, "#SIGNED_BY_CALLER",
        "//*[local-name()=\"CallerInformationSystemSignature\"]", cert, XML::Signer::Algorithm::XMLDSigSmev);

    REQUIRE_NOTHROW(xmlSigner.verify(requestId, signedXml));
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
            REQUIRE_NOTHROW(xmlSigner.verify(requestId, xml));
        }
    }
}

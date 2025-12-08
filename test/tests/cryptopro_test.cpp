// clazy:excludeall=non-pod-global-static

#include <QDir>
#include <QNetworkAccessManager>

#include <lib/3rdparty/catch/catch.hpp>
#include <lib/core/context.h>
#include <lib/core/exception.h>
#include <lib/core/finalize.h>
#include <lib/crypto/cert_info_fetcher.h>
#include <lib/crypto/cms_signer.h>
#include <lib/crypto/cryptopro/impl/cert_info_fetcher.h>
#include <lib/crypto/cryptopro/impl/config.h>
#ifdef USE_CRYPTOPRO_DSS
#include <lib/crypto/cryptopro/impl/cp_dss.h>
#endif
#include <lib/crypto/cryptopro/impl/crypto_context_provider.h>
#include <lib/crypto/cryptopro/impl/key_containers.h>
#include <lib/crypto/cryptopro/impl/key_containers_enumerator.h>
#include <lib/crypto/cryptopro/impl/key_containers_file_store.h>
#include <lib/crypto/cryptopro/impl/license_metrics_service.h>
#include <lib/crypto/cryptopro/impl/mutex.h>
#include <lib/crypto/cryptopro/impl/name_file.h>
#include <lib/crypto/cryptopro/impl/tools.h>
#include <lib/crypto/cryptopro/provider.h>
#include <lib/crypto/digest.h>
#include <lib/crypto/signer.h>
#include <lib/telemetry/stub/metrics/provider.h>
#include <test/tools.h>

#include "../mocks/mocked_crypto.h"
#include "../mocks/test_module.h"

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

Config::ConfigNode createConfig()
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
    cert["serial"] = "7AA3239AE162F6F47F179D4D36CDD4BFE7188602";
    certs.append(cert);

    QMap<QString, QVariant> certStore;
    certStore["name"] = "my";
    certStore["type"] = "user";
    certStore["certs"] = certs;

    config["certStore"] = certStore;

    return createConfigNode(config);
}

Crypto::ProviderOpts createProviderOpts()
{
    return Crypto::ProviderOpts {
        .config = createConfig(),
        .keyContainerProvider = makeNNShared<MockedKeyContainerProvider>(),
    };
}

Crypto::CryptoPro::Provider::Opts createCpOpts()
{
    TestModule m;
    return {
        .networkAccessManager = m.networkAccessManager(),
        .metricsProvider = m.metricsProvider(),
    };
}

}

TEST_CASE("CPCSP: Calc hash", "[cryptopro]")
{
    auto config = createProviderOpts();
    auto data = readResource("smev3_data.xml");
    auto digest = Crypto::CryptoPro::Provider(config, createCpOpts()).getDigest();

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
    auto config = createProviderOpts();
    auto signer = Crypto::CryptoPro::Provider(config, createCpOpts()).getSigner();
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

TEST_CASE("CPCSP: Sign hash", "[cryptopro]")
{
    auto config = createProviderOpts();
    auto cpOpts = createCpOpts();
    auto digest = Crypto::CryptoPro::Provider(config, cpOpts).getDigest();
    auto signer = Crypto::CryptoPro::Provider(config, cpOpts).getSigner();

    auto data = readResource("smev3_data.xml");
    auto hash = digest->calc(ctx, Crypto::Digest::Algorithm::GOST_3411_2012_256, data);

    auto signatureFromHash = signer->signHash(ctx, hash, KEY_ALIAS_GOST_256);
    auto signatureFromData = signer->sign(ctx, data, KEY_ALIAS_GOST_256);

    REQUIRE(signer->verifyHash(ctx, hash, signatureFromHash, KEY_ALIAS_GOST_256));
    REQUIRE(signer->verify(ctx, data, signatureFromHash, KEY_ALIAS_GOST_256));
    REQUIRE(signer->verifyHash(ctx, hash, signatureFromData, KEY_ALIAS_GOST_256));
}

TEST_CASE("CPCSP: Sign CMS", "[cryptopro]")
{
    auto config = createProviderOpts();
    auto signer = Crypto::CryptoPro::Provider(config, createCpOpts()).getCMSSigner();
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

    test("GOST 2012-256", 897, KEY_ALIAS_GOST_256);
    test("GOST 2012-512", 1166, KEY_ALIAS_GOST_512);
    test("RSA-2048", 1220, KEY_ALIAS_RSA_2048);
    test("RSA-4096", 1988, KEY_ALIAS_RSA_4096);
}

TEST_CASE("CPCSP: Get certificate body", "[cryptopro]")
{
    auto config = createProviderOpts();
    auto infoFetcher = Crypto::CryptoPro::Provider(config, createCpOpts()).getCertInfoFetcher();
    auto certInfo = infoFetcher->get(ctx, KEY_ALIAS_GOST_256);
    REQUIRE(certInfo.body.size() == 409);
    REQUIRE(certInfo.subject.toStdString() == "CN=Test GOST 12 256");
    REQUIRE(certInfo.issuer.toStdString() == "CN=Test GOST 12 256");
    REQUIRE(certInfo.signatureAlgOid == "1.2.643.7.1.1.3.2");

    auto certInfo2 = infoFetcher->get(ctx, CERT_ALIAS_GOST_256_IN_STORE);
    REQUIRE(certInfo2 == certInfo);
}

TEST_CASE("CPCSP: Verify signature with cert from cert store", "[cryptopro]")
{
    auto config = createProviderOpts();
    auto signer = Crypto::CryptoPro::Provider(config, createCpOpts()).getSigner();
    auto data = readResource("smev3_data.xml");
    auto signature = signer->sign(ctx, data, KEY_ALIAS_GOST_256);
    REQUIRE(signer->verify(ctx, data, signature, CERT_ALIAS_GOST_256_IN_STORE));
}

TEST_CASE("CPCSP: Read and change container name in name file", "[cryptopro]")
{
    auto nameFileData = readResource("name.key");
    Crypto::CryptoPro::Impl::NameFile nameFile(nameFileData);
    REQUIRE(nameFile.getName() == "test_rsa_2048");
    nameFile.setName("test_name");
    REQUIRE(nameFile.getName() == "test_name");
    REQUIRE(nameFile.getData() != nameFileData);
    nameFile.setName("test_rsa_2048");
    REQUIRE(nameFile.getData() == nameFileData);
}

std::vector<Crypto::KeyContainer::File> readContainerFiles(const QString& path)
{
    auto entries = QDir(getResourceFilePath(path)).entryInfoList(QDir::Files);
    return entries >> mapToVector([](const QFileInfo& fi) {
        QFile file(fi.absoluteFilePath());
        if (!file.open(QFile::ReadOnly))
            throw Core::InternalErrorException("<dff595a7>");
        return Crypto::KeyContainer::File {
            .name = fi.fileName(),
            .body = file.readAll(),
        };
    });
}

TEST_CASE("CPCSP: Key containers file store", "[cryptopro]")
{
    QString keysDir = QDir().tempPath() + QDir::separator() + "keys";
    QDir(keysDir).removeRecursively();
    auto copyCommand = QString("cp -r \"%1\" \"%2\"").arg(getResourceFilePath("../../scripts/keys"), QDir().tempPath());
    if (system(copyCommand.toStdString().c_str()) != 0)
        throw Core::InternalErrorException("<c0dbb551>");

    Crypto::CryptoPro::Impl::KeyContainersFileStore store(keysDir);

    SECTION("Find container files by name")
    {
        auto files = store.findContainerFilesByName("test_rsa_2048");
        REQUIRE(!files.empty());
    }

    SECTION("Generate unique name")
    {
        auto name = store.generateUniqueNameForContainer("test_rsa_2048");
        REQUIRE(name == "testrsa2.000");
        auto name2 = store.generateUniqueNameForContainer("testrgos");
        REQUIRE(name2 == "testrgos.002");
    }

    SECTION("Save container")
    {
        auto files = readContainerFiles("../../scripts/keys/testrgos.000");
        store.saveContainerFiles("test_gost_2048", files);
        auto filesFromStore = store.findContainerFilesByName("test_gost_2048");
        REQUIRE(!filesFromStore.empty());
    }

    SECTION("Error is save empty container")
    {
        std::vector<Crypto::KeyContainer::File> files;
        auto entriesBefore = QDir(keysDir).entryList(QDir::NoDotAndDotDot | QDir::Dirs);
        REQUIRE_THROWS_WITH(store.saveContainerFiles("test_gost_2048", files), Contains("63024216"));
        auto entriesAfter = QDir(keysDir).entryList(QDir::NoDotAndDotDot | QDir::Dirs);
        REQUIRE(entriesBefore == entriesAfter);
    }
}

TEST_CASE("CPCSP: Key containers", "[cryptopro]")
{
    auto opts = createProviderOpts();
    auto cpOpts = createCpOpts();
    auto conf = std::make_shared<Crypto::CryptoPro::Impl::Config>(opts.config);
    auto store = makeNNShared<Crypto::CryptoPro::Impl::KeyContainersFileStore>(conf->keyStoreDir);
    Id containerId = "123";
    Crypto::KeyContainer cont = {
        .id = containerId,
        .name = containerId,
        .pin = "123456",
        .files = readContainerFiles("../../scripts/keys/testrgos.000"),
    };

    std::static_pointer_cast<MockedKeyContainerProvider>(opts.keyContainerProvider.as_nullable())->onProvide =
        [&](const QString& id) { return id == containerId ? std::optional<Crypto::KeyContainer>(cont) : std::nullopt; };

    auto cryptoContextProvider = makeNNShared<Crypto::CryptoPro::Impl::CryptoContextProvider>(
        Crypto::CryptoPro::Impl::CryptoContextProvider::Opts {
            .config = conf,
            .keyContainerProvider = opts.keyContainerProvider,
            .store = store,
        });

    Crypto::CryptoPro::Impl::KeyContainers keyContainers(Crypto::CryptoPro::Impl::KeyContainers::Opts {
        .mutex = makeNNShared<Crypto::CryptoPro::Impl::Mutex>(false),
        .store = store,
        .cryptoContextProvider = cryptoContextProvider,
    });

    SECTION("Validate empty key container")
    {
        Crypto::KeyContainer cont;
        REQUIRE_THROWS_WITH(keyContainers.validate(ctx, cont), Contains("a4426879"));
    }

    SECTION("Validate key container without name")
    {
        keyContainers.validate(ctx, cont);
        REQUIRE(cont.name.toStdString() == cont.id.toStdString());
    }

    SECTION("Validate key container with specified name")
    {
        cont.name = "my_container";
        cont.group = "group";
        keyContainers.validate(ctx, cont);
        REQUIRE(cont.name.toStdString() == "my_container");
        auto nameIt
            = std::find_if(cont.files.begin(), cont.files.end(), [](const auto& f) { return f.name == "name.key"; });
        Crypto::CryptoPro::Impl::NameFile nf(nameIt->body);
        REQUIRE(nf.getName().toStdString() == "group/my_container");
    }

    SECTION("Access to container by ID")
    {
        auto signer = Crypto::CryptoPro::Provider(opts, cpOpts).getSigner();
        auto dataToSign = QByteArray(10, ' ');
        auto result = signer->sign(ctx, dataToSign, containerId);
        finalize { store->deleteContainerFiles(containerId); };

        REQUIRE(!result.isEmpty());
    }
}

TEST_CASE("Parse X500 name", "[cryptopro]")
{
    SECTION("One with quotes")
    {
        auto res = Crypto::CryptoPro::Impl::parseX500Name("O=\"LLC \"\"РНД Софт\"\"\"");
        vector<pair<QString, QString>> expected = { pair("O", "LLC \"РНД Софт\"") };
        REQUIRE(res == expected);
    }

    SECTION("Hard")
    {
        auto res = Crypto::CryptoPro::Impl::parseX500Name("2.5.4.6=RU, 2.5.4.8=77 г. Москва, 2.5.4.7=г. Москва, 2.5.4.9=\"ул. Неглинная, д. 12\", 2.5.4.10=Банк России, 2.5.4.3=Центральный банк Российской Федерации, 1.2.643.100.1=1037700013020, 1.2.643.100.4=7702235133\"");
        vector<pair<QString, QString>> expected = { pair("O", "LLC \"РНД Софт\"") };
        REQUIRE(res == expected);
    }

    SECTION("Many without quotes")
    {
        auto s = "E=ivan@example.ru, C=RU, S=61 Ростовская область, L=Г. РОСТОВ-НА-ДОНУ, G=ИВАН ИВАНОВИЧ, SN=ИВАНОВ, "
                 "СНИЛС=123456789, ИНН=987654321, CN=ИВАНОВ ИВАН ИВАНОВИЧ";
        auto res = Crypto::CryptoPro::Impl::parseX500Name(s)
            >> mapToVector([](auto p) { return pair(p.first.toStdString(), p.second.toStdString()); });
        vector<pair<string, string>> expected = {
            pair("E", "ivan@example.ru"),
            pair("C", "RU"),
            pair("S", "61 Ростовская область"),
            pair("L", "Г. РОСТОВ-НА-ДОНУ"),
            pair("G", "ИВАН ИВАНОВИЧ"),
            pair("SN", "ИВАНОВ"),
            pair("СНИЛС", "123456789"),
            pair("ИНН", "987654321"),
            pair("CN", "ИВАНОВ ИВАН ИВАНОВИЧ"),
        };
        REQUIRE(res == expected);
    }
}

TEST_CASE("Enum containers", "[cryptopro]")
{
    auto containers = Crypto::CryptoPro::Impl::KeyContainersEnumerator::enumNames(
        { Crypto::CryptoPro::Impl::KeyContainersEnumerator::KeyType::HDImage });
    REQUIRE(!containers.empty());
}

TEST_CASE("Parse FQCN name", "[cryptopro]")
{
    using namespace Crypto::CryptoPro::Impl;
    auto parsed = parseFqcnName("\\\\.\\Aktiv Rutoken lite 00 00\\OOO-agg2025");
    REQUIRE(parsed.keyName.toStdString() == "OOO-agg2025");
    REQUIRE(parsed.storage.toStdString() == "Aktiv Rutoken lite 00 00");
}

TEST_CASE("Parse license", "[cryptopro]")
{
    using namespace Crypto::CryptoPro::Impl;

    SECTION("Valid")
    {
        auto l = LicenseMetricsService::parseLicense(R"X(License validity:
5050180007EZP59XXXXXXXXXX
license  - permanent
License type: TLS Server.
Restrictions: 20000)X");
        REQUIRE(l.type.toStdString() == "TLS Server");
        REQUIRE(l.serial.toStdString() == "5050180007EZP59XXXXXXXXXX");
        REQUIRE(l.valid == true);
    }
    SECTION("Valid")
    {
        auto l = LicenseMetricsService::parseLicense(R"X(License validity:
5050C60000019WMZ6XXXXXXXX
license  - permanent
License type: Client.)X");
        REQUIRE(l.type.toStdString() == "Client");
        REQUIRE(l.serial.toStdString() == "5050C60000019WMZ6XXXXXXXX");
        REQUIRE(l.valid == true);
    }

    SECTION("Demo")
    {
        auto l = LicenseMetricsService::parseLicense(R"X(License validity:
5050N4003001BT72MXXXXXXXX
Expires: 67 day(s)
License type: Demo.)X");
        REQUIRE(l.type.toStdString() == "Demo");
        REQUIRE(l.serial.toStdString() == "5050N4003001BT72MXXXXXXXX");
        REQUIRE(l.valid == true);
        REQUIRE(l.expiresInDays.value() == 67);
    }

    SECTION("Expired")
    {
        auto l = LicenseMetricsService::parseLicense(R"X(License validity:
5050N4003001BT72MA83QF3T0
License is expired or not yet valid
Error code:3)X");
        REQUIRE(l.type.toStdString() == "");
        REQUIRE(l.serial.toStdString() == "5050N4003001BT72MA83QF3T0");
        REQUIRE(l.valid == false);
        REQUIRE(l.expiresInDays.has_value() == false);
    }
}

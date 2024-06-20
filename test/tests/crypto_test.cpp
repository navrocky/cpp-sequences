// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>
#include <test/tools.h>

#include <lib/core/config.h>
#include <lib/core/exception.h>
#include <lib/crypto/asn1_parser.h>
#include <lib/crypto/blob_format_detector.h>
#include <lib/crypto/pem_parser.h>

using namespace std;
using namespace Catch;

TEST_CASE("Detect blob format", "[crypto]")
{
    SECTION("PEM")
    {
        REQUIRE(Crypto::BlobFormatDetector::detect(readResource("keys/test_rsa_2048/key.pem"))
            == Crypto::BlobFormatDetector::Format::PEM);
        REQUIRE(Crypto::BlobFormatDetector::detect(readResource("keys/test_rsa_2048/cert.pem"))
            == Crypto::BlobFormatDetector::Format::PEM);
        REQUIRE(Crypto::BlobFormatDetector::detect(readResource("keys/RSA.txt"))
            == Crypto::BlobFormatDetector::Format::PEM);
    }
    SECTION("ZIP")
    {
        REQUIRE(Crypto::BlobFormatDetector::detect(readResource("keys/test_rsa_4096.zip"))
            == Crypto::BlobFormatDetector::Format::ZIP);
    }
    SECTION("DER")
    {
        REQUIRE(Crypto::BlobFormatDetector::detect(readResource("keys/test_rsa_2048/cert.der"))
            == Crypto::BlobFormatDetector::Format::DER);
    }
}

TEST_CASE("Parse PEM", "[crypto]")
{
    SECTION("Simple")
    {
        auto items = Crypto::PEMParser::parse(readResource("keys/test_rsa_2048/key.pem"));
        REQUIRE(items.size() == 1);
        REQUIRE(items[0].type == "PRIVATE KEY");
        REQUIRE(items[0].body.size() == 1217);
    }
    SECTION("Multiple")
    {
        auto items = Crypto::PEMParser::parse(readResource("keys/RSA.txt"));
        REQUIRE(items.size() == 4);
        REQUIRE(items[0].type == "PUBLIC KEY");
        REQUIRE(items[0].body.size() == 294);
        REQUIRE(items[1].type == "CERTIFICATE");
        REQUIRE(items[2].type == "PUBLIC KEY");
        REQUIRE(items[3].type == "CERTIFICATE");
    }
}

TEST_CASE("Parse ASN1", "[crypto]")
{
    SECTION("name.key")
    {
        Crypto::Asn1::DerCoder coder;
        auto keyData = readResource("name.key");
        auto node = coder.decode(keyData);
        REQUIRE(node.type.tag == Crypto::Asn1::TypeStandardTags::SEQUENCE);
        REQUIRE(node.children.size() == 1);
        REQUIRE(node.children[0].type.tag == Crypto::Asn1::TypeStandardTags::IA5_STRING);
        REQUIRE(node.children[0].type.clazz == Crypto::Asn1::TypeClass::UNIVERSAL);
        REQUIRE(node.children[0].toString() == "test_rsa_2048");

        auto encodedData = coder.encode(node);
        REQUIRE(keyData == encodedData);
    }
}

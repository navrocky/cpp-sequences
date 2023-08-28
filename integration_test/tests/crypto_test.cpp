// clazy:excludeall=non-pod-global-static

#include <QDebug>

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>

#include "../tools.h"
#include <lib/3rdparty/catch/catch.hpp>

TEST_CASE("Get cert info", "[crypto]")
{
    // Disabled because failed on CI. Manual run is working
//    SECTION("Valid certificate")
//    {
//        runWithSigner("config_csp.yml", [](const SignerRunContextPtr& ctx, QNetworkAccessManager& manager) {
//            QNetworkRequest request(QUrl(ctx->baseUrl + "/v2/get_cert_info?cert=test_gost12_256"));
//            setDefaultBasicAuth(request);
//            auto reply = awaitAndCheckForSuccess(manager.get(request));

//            auto o = QJsonDocument::fromJson(reply->readAll()).object();
//            auto base64 = o["body"].toString().toUtf8();
//            auto data = QByteArray::fromBase64(base64);
//            auto md5 = QCryptographicHash::hash(data, QCryptographicHash::Md5);

//            REQUIRE(o["signatureAlgOid"].toString() == "1.2.643.7.1.1.3.2");
//            REQUIRE(o["subject"].toString() == "AU, Some-State, Internet Widgits Pty Ltd");
//            REQUIRE(o["issuer"].toString() == "AU, Some-State, Internet Widgits Pty Ltd");
//            REQUIRE(o["serial"].toString() == "7c05304740ff3c170afc9b108d62bdc16f624ad0");
//            REQUIRE(o["notBefore"].toString() == "2023-03-20T12:55:21Z");
//            REQUIRE(o["notAfter"].toString() == "2024-03-19T12:55:21Z");

//            QFile f(getResourceFilePath("test_gost12_256.der"));
//            REQUIRE(f.open(QFile::ReadOnly));
//            auto expectedMd5 = QCryptographicHash::hash(f.readAll(), QCryptographicHash::Md5);

//            REQUIRE(md5 == expectedMd5);
//        });
//    }
    SECTION("Missing certificate")
    {
        runWithSigner("config_csp.yml", [](const SignerRunContextPtr& ctx, QNetworkAccessManager& manager) {
            QNetworkRequest request(QUrl(ctx->baseUrl + "/v2/get_cert_info?cert=missing"));
            setDefaultBasicAuth(request);
            auto reply = await(makePromise(manager.get(request)));

            auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();

            REQUIRE(status == 404);
        });
    }
}

// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <QDebug>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>

#include <lib/test/await.h>

#include "../tools.h"

TEST_CASE("Get cert info", "[crypto]")
{
    SECTION("Valid certificate")
    {
        runWithSigner("config_csp.yml", [](const SignerRunContextPtr& ctx, QNetworkAccessManager& manager) {
            QNetworkRequest request(QUrl(ctx->baseUrl + "/v2/get_cert_info?cert=test_gost12_256"));
            setDefaultBasicAuth(request);
            auto reply = awaitAndCheckForSuccess(manager.get(request));

            auto o = QJsonDocument::fromJson(reply->readAll()).object();
            auto base64 = o["body"].toString().toUtf8();
            auto data = QByteArray::fromBase64(base64);
            auto md5 = QCryptographicHash::hash(data, QCryptographicHash::Md5);

            REQUIRE(o["signatureAlgOid"].toString().toStdString() == "1.2.643.7.1.1.3.2");
            REQUIRE(o["subject"].toString().toStdString() == "C=AU, S=Some-State, O=Internet Widgits Pty Ltd");
            REQUIRE(o["issuer"].toString().toStdString() == "C=AU, S=Some-State, O=Internet Widgits Pty Ltd");
            REQUIRE(o["serial"].toString().toStdString() == "53b5ed338333039a777c239a3be4a42873b72273");
            REQUIRE(o["notBefore"].toString().toStdString() == "2024-06-25T08:47:48Z");
            REQUIRE(o["notAfter"].toString().toStdString() == "2034-06-23T08:47:48Z");

            QFile f(getResourceFilePath("test_gost12_256.der"));
            REQUIRE(f.open(QFile::ReadOnly));
            auto expectedMd5 = QCryptographicHash::hash(f.readAll(), QCryptographicHash::Md5);

            REQUIRE(md5 == expectedMd5);
        });
    }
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

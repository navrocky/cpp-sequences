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
    SECTION("Valid certificate")
    {
        runWithSigner("config_csp.yml", [](const SignerRunContextPtr& ctx, QNetworkAccessManager& manager) {
            QNetworkRequest request(QUrl(ctx->baseUrl + "/v2/get_cert?cert=test_gost12_256"));
            auto reply = awaitAndCheckForSuccess(manager.get(request));

            auto o = QJsonDocument::fromJson(reply->readAll()).object();
            auto base64 = o["body"].toString().toUtf8();
            auto data = QByteArray::fromBase64(base64);
            auto md5 = QCryptographicHash::hash(data, QCryptographicHash::Md5);

            QFile f(getResourceFilePath("test_gost12_256.der"));
            REQUIRE(f.open(QFile::ReadOnly));
            auto expectedMd5 = QCryptographicHash::hash(f.readAll(), QCryptographicHash::Md5);

            REQUIRE(md5 == expectedMd5);
        });
    }
    SECTION("Missing certificate")
    {
        runWithSigner("config_csp.yml", [](const SignerRunContextPtr& ctx, QNetworkAccessManager& manager) {
            QNetworkRequest request(QUrl(ctx->baseUrl + "/v2/get_cert?cert=missing"));

            auto reply = await(makePromise(manager.get(request)));

            auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();

            REQUIRE(status == 404);
        });
    }
}

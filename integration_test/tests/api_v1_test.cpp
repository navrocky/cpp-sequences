// clazy:excludeall=non-pod-global-static

#include <QHttpMultiPart>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QUrlQuery>

#include <lib/3rdparty/catch/catch.hpp>

#include "../tools.h"

namespace {

const auto cert = "test_gost12_256";
const auto content = "Sample content";

const auto contentTypeFormUrlEncoded = "application/x-www-form-urlencoded";

using Params = std::map<QString, QString>;

QJsonObject postUrlEncodedRequest(
    const SignerRunContextPtr& ctx, QNetworkAccessManager& manager, const QString& path, const Params& params)
{
    QNetworkRequest request(QUrl(ctx->baseUrl + path));
    QUrlQuery q;
    for (const auto& p : params) {
        q.addQueryItem(p.first, p.second);
    }
    request.setHeader(QNetworkRequest::ContentTypeHeader, contentTypeFormUrlEncoded);
    setDefaultBasicAuth(request);
    auto reply = awaitAndCheckForSuccess(manager.post(request, q.toString().replace("+", "%2B").toUtf8()));
    return QJsonDocument::fromJson(reply->readAll()).object();
}

void testRAWSign(const std::function<QNetworkReply*(QNetworkRequest&, QNetworkAccessManager&)>& block)
{
    REQUIRE_NOTHROW([&block]() {
        runWithSigner("config_csp.yml", [block](const SignerRunContextPtr& ctx, QNetworkAccessManager& manager) {
            QNetworkRequest request(QUrl(ctx->baseUrl + "/raw"));
            auto reply = awaitAndCheckForSuccess(block(request, manager));
            auto o = QJsonDocument::fromJson(reply->readAll()).object();
            REQUIRE(o["signature"].toString().size() == 88);
            REQUIRE(o["certificate_algorithm"].toString() == "1.2.643.7.1.1.3.2");
            REQUIRE(o["certificate"].toString().size() == 548);
        });
    }());
}

}

TEST_CASE("RAW sign", "[api_v1]")
{
    SECTION("Query params")
    {
        testRAWSign([](QNetworkRequest& request, QNetworkAccessManager& manager) {
            QUrlQuery q;
            q.addQueryItem("cert", cert);
            q.addQueryItem("content", content);

            auto url = request.url();
            url.setQuery(q);
            request.setHeader(QNetworkRequest::ContentTypeHeader, "application/octet-stream");
            request.setUrl(url);
            setDefaultBasicAuth(request);
            return manager.post(request, QByteArray());
        });
    }

    SECTION("Url encoded")
    {
        testRAWSign([](QNetworkRequest& request, QNetworkAccessManager& manager) {
            QUrlQuery q;
            q.addQueryItem("cert", cert);
            q.addQueryItem("content", content);
            request.setHeader(QNetworkRequest::ContentTypeHeader, contentTypeFormUrlEncoded);
            setDefaultBasicAuth(request);
            return manager.post(request, q.toString().toUtf8());
        });
    }

    SECTION("Multipart")
    {
        testRAWSign([](QNetworkRequest& request, QNetworkAccessManager& manager) {
            auto mp = new QHttpMultiPart(QHttpMultiPart::FormDataType);

            QHttpPart certPart;
            certPart.setHeader(QNetworkRequest::ContentDispositionHeader, QVariant("form-data; name=\"cert\""));
            certPart.setBody(cert);
            mp->append(certPart);

            QHttpPart contentPart;
            contentPart.setHeader(QNetworkRequest::ContentTypeHeader, QVariant("application/octet-stream"));
            contentPart.setHeader(QNetworkRequest::ContentDispositionHeader, QVariant("form-data; name=\"content\""));
            contentPart.setBody(content);
            mp->append(contentPart);

            setDefaultBasicAuth(request);

            auto reply = manager.post(request, mp);
            mp->setParent(reply);
            return reply;
        });
    }
}

TEST_CASE("SMIME sign", "[api_v1]")
{
    REQUIRE_NOTHROW([]() {
        runWithSigner("config_csp.yml", [](const SignerRunContextPtr& ctx, QNetworkAccessManager& manager) {
            auto o = postUrlEncodedRequest(ctx, manager, "/smime", Params { { "cert", cert }, { "content", content } });
            REQUIRE(o["signature"].toString().size() == 1196);
            REQUIRE(o["certificate_algorithm"].toString() == "1.2.643.7.1.1.3.2");
            REQUIRE(o["certificate"].toString().size() == 548);
        });
    }());
}

TEST_CASE("RAW sign verify", "[api_v1]")
{
    REQUIRE_NOTHROW([]() {
        runWithSigner("config_csp.yml", [](const SignerRunContextPtr& ctx, QNetworkAccessManager& manager) {
            auto signature = postUrlEncodedRequest(
                ctx, manager, "/raw", Params { { "cert", cert }, { "content", content } })["signature"]
                                 .toString();

            auto valid = postUrlEncodedRequest(ctx, manager, "/verify_raw",
                Params { { "cert", cert }, { "content", content }, { "signature", signature } })["valid"]
                             .toBool();

            REQUIRE(valid);
        });
    }());
}

TEST_CASE("Calc cert digest", "[api_v1]")
{
    REQUIRE_NOTHROW([]() {
        runWithSigner("config_csp.yml", [](const SignerRunContextPtr& ctx, QNetworkAccessManager& manager) {
            auto digest = QByteArray::fromBase64(postUrlEncodedRequest(ctx, manager, "/calc_cert_digest",
                Params { { "cert", cert }, { "algorithm", "GOST_3411_2012" } })["digest"]
                                                     .toString()
                                                     .toUtf8());
            REQUIRE(digest.size() == 32);
        });
    }());
}

TEST_CASE("XML sign", "[api_v1]")
{
    REQUIRE_NOTHROW([]() {
        runWithSigner("config_csp.yml", [](const SignerRunContextPtr& ctx, QNetworkAccessManager& manager) {
            auto content = readResource("smev3_data.xml");
            auto signedContent = postUrlEncodedRequest(ctx, manager, "/xmldsig",
                Params { { "cert", cert }, { "content", content }, { "references", "#SIGNED_BY_CALLER" },
                    { "target", "//*[local-name() = \"CallerInformationSystemSignature\"]" } })["signed_content"]
                                     .toString();
            REQUIRE(signedContent.contains("ds:Signature"));
        });
    }());
}

// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <proto/api.pb.h>

#include <QDebug>

#include <QNetworkAccessManager>
#include <QNetworkReply>

#include "../tools.h"
#include <lib/test/await.h>

TEST_CASE("Get certificate", "[notarius]")
{
    runWithSigner("config_csp.yml", [](const SignerRunContextPtr& ctx, QNetworkAccessManager& manager) {
        CertificateRequest certReq;
        certReq.set_certificateid("test_gost12_256");
        auto requestData = QByteArray::fromStdString(certReq.SerializeAsString());
        auto url = QUrl(ctx->baseUrl);
        url.setPath("/CERTIFICATE");
        QNetworkRequest networkRequest(url);
        auto reply = awaitAndCheckForSuccess(manager.post(networkRequest, requestData));
        auto responseData = reply->readAll();
        REQUIRE(
            reply->header(QNetworkRequest::ContentTypeHeader).toString().toStdString() == "application/octet-stream");
        REQUIRE(!responseData.isEmpty());
        CertificateResponse certRes;
        REQUIRE(certRes.ParseFromArray(responseData.data(), responseData.size()));
        REQUIRE(!certRes.data().certificate().empty());
        REQUIRE(certRes.data().serial() == "7aa3239ae162f6f47f179d4d36cdd4bfe7188602");
    });
}

TEST_CASE("Sign and verify", "[notarius]")
{
    runWithSigner("config_csp.yml", [](const SignerRunContextPtr& ctx, QNetworkAccessManager& manager) {
        std::string certificate;
        std::string signature;
        std::string testData = "Test data";
        std::string algorithm = "GOST3411_2012_256withGOST3410_2012_256";

        // Sign
        {
            SignRequest signReq;
            signReq.set_certificateid("test_gost12_256");
            signReq.set_algorithm(algorithm);
            signReq.set_data(testData);
            auto requestData = QByteArray::fromStdString(signReq.SerializeAsString());
            auto url = QUrl(ctx->baseUrl);
            url.setPath("/SIGN");
            QNetworkRequest networkRequest(url);
            auto reply = awaitAndCheckForSuccess(manager.post(networkRequest, requestData));
            auto res = reply->readAll();
            REQUIRE(reply->header(QNetworkRequest::ContentTypeHeader).toString().toStdString()
                == "application/octet-stream");
            REQUIRE(!res.isEmpty());
            SignResponse signRes;
            REQUIRE(signRes.ParseFromArray(res.data(), res.size()));
            REQUIRE(signRes.data().algorithm() == algorithm);
            REQUIRE(!signRes.data().certificate().empty());
            REQUIRE(!signRes.data().signature().empty());
            certificate = signRes.data().certificate();
            signature = signRes.data().signature();
        }

        // Verify
        {
            VerifyRequest verifyReq;
            verifyReq.set_certificate(certificate);
            verifyReq.set_signature(signature);
            verifyReq.set_data(testData);
            auto requestData = QByteArray::fromStdString(verifyReq.SerializeAsString());
            auto url = QUrl(ctx->baseUrl);
            url.setPath("/VERIFY");
            QNetworkRequest networkRequest(url);
            auto reply = awaitAndCheckForSuccess(manager.post(networkRequest, requestData));
            auto res = reply->readAll();
            REQUIRE(reply->header(QNetworkRequest::ContentTypeHeader).toString().toStdString()
                == "application/octet-stream");
            REQUIRE(!res.isEmpty());
            VerifyResponse verifyRes;
            REQUIRE(verifyRes.ParseFromArray(res.data(), res.size()));
            REQUIRE(verifyRes.res().isvalid());
        }
    });
}

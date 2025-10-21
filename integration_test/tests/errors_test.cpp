// clazy:excludeall=non-pod-global-static

#include <QDebug>

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QUrlQuery>

#include "../tools.h"
#include <lib/3rdparty/catch/catch.hpp>
#include <lib/core/http_client_tools.h>
#include <lib/test/await.h>

TEST_CASE("Handle exception in API controller", "[errors]")
{
    runWithSigner("config.yml", [](const SignerRunContextPtr& ctx, QNetworkAccessManager& manager) {
        auto execRequest = [ctx, &manager](const QString& type, int expectedStatus) {
            SECTION(QString("Handle type %1").arg(type).toStdString())
            {
                QUrlQuery query;
                query.addQueryItem("type", type);
                query.addQueryItem("message", "<389a9eb6> Bang");
                auto url = QUrl(ctx->baseUrl + "/debug/error");
                url.setQuery(query);

                auto reply = await(makePromise(manager.get(QNetworkRequest(url))));

                auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
                REQUIRE(status == expectedStatus);

                auto json = reply->readAll();
                QJsonParseError err;
                auto o = QJsonDocument::fromJson(json, &err).object();
                REQUIRE(err.error == QJsonParseError::NoError);

                REQUIRE(o["uid"] == "389a9eb6");
                REQUIRE(o["error"] == "Bang");
                REQUIRE(o["code"] == type);
            }
        };

        execRequest(Core::StdError::IllegalArgument, 400);
        execRequest(Core::StdError::Unauthorized, 401);
        execRequest(Core::StdError::Forbidden, 403);
        execRequest(Core::StdError::NotFound, 404);
        execRequest(Core::StdError::InternalError, 500);
        execRequest(Core::StdError::NotImplemented, 501);
    });
}

TEST_CASE("Handle authorization", "[errors]")
{
    runWithSigner("config.yml", [](const SignerRunContextPtr& ctx, QNetworkAccessManager& manager) {
        auto callProtected = [&ctx, &manager](const std::function<void(QNetworkRequest&)>& prepareRequest = nullptr) {
            auto url = QUrl(ctx->baseUrl + "/debug/protected");
            QNetworkRequest request(url);
            if (prepareRequest)
                prepareRequest(request);
            auto reply = await(makePromise(manager.get(request)));
            return reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        };

        SECTION("Call protected method without authorization")
        {
            auto status = callProtected();
            REQUIRE(status == 401);
        }
        SECTION("Call protected method with proper authorization")
        {
            auto status = callProtected([](QNetworkRequest& r) { setDefaultBasicAuth(r); });
            REQUIRE(status == 200);
        }
        SECTION("Call protected method with wrong password")
        {
            auto status = callProtected([](QNetworkRequest& r) { Core::setBasicAuth(r, "signer", "1234567"); });
            REQUIRE(status == 403);
        }
    });
}

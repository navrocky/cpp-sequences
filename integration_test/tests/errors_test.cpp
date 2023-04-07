// clazy:excludeall=non-pod-global-static

#include <QDebug>

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QUrlQuery>

#include "../tools.h"
#include <lib/3rdparty/catch/catch.hpp>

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
        execRequest(Core::StdError::InternalError, 500);
        execRequest(Core::StdError::ObjectNotFound, 404);
    });
}

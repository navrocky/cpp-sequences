// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <QNetworkReply>

#include "../tools.h"

TEST_CASE("SSL request test", "[ssl]")
{
    runWithSigner(SignerOptions { .useSSL = true }, [](const SignerRunContextPtr& ctx, QNetworkAccessManager& manager) {
        QNetworkRequest request(QUrl(ctx->baseUrl + "/healthcheck"));
        auto reply = awaitAndCheckForSuccess(manager.get(request));
        auto response = reply->readAll().toStdString();
        REQUIRE(response == "Everything is fine");
    });
}

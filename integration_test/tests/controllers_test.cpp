// clazy:excludeall=non-pod-global-static

#include <lib/3rdparty/catch/catch.hpp>

#include <QNetworkAccessManager>
#include <QNetworkReply>

#include "../tools.h"


TEST_CASE("Ignore trailing slash in path", "[controllers]")
{
    runWithSigner("config_csp.yml", [](const SignerRunContextPtr& ctx, QNetworkAccessManager& manager) {
        QNetworkRequest request(QUrl(ctx->baseUrl + "/healthcheck"));
        awaitAndCheckForSuccess(manager.get(request));

        QNetworkRequest requestWithSlash(QUrl(ctx->baseUrl + "/healthcheck/"));
        awaitAndCheckForSuccess(manager.get(requestWithSlash));
    });

}

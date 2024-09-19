// clazy:excludeall=non-pod-global-static

#include <QDebug>

#include <QNetworkAccessManager>
#include <QNetworkReply>

#include "../tools.h"
#include <lib/3rdparty/catch/catch.hpp>
#include <lib/test/await.h>

TEST_CASE("Log request ID from incoming request", "[logging]")
{
    runWithApp([]() {
        QNetworkAccessManager manager;
        auto ctx = runSigner(manager);

        auto requestId = "501a76831b6e4cac80c732cffb14ad0f";

        QNetworkRequest request(QUrl(ctx->baseUrl));
        request.setRawHeader("X-Request-Id", requestId);
        awaitAndCheckForSuccess(manager.get(request));

        ctx->proc->terminate();
        auto result = await(ctx->resultPromise);

        REQUIRE(result.stdout.contains(QString("{%1} Received GET request to /").arg(requestId)));
    });
}

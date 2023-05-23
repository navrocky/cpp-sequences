// clazy:excludeall=non-pod-global-static

#include <memory>
#include <signal.h>

#include <QFile>
#include <QNetworkReply>
#include <QTemporaryFile>

#include "../tools.h"
#include <lib/3rdparty/catch/catch.hpp>
#include <lib/3rdparty/qtpromise/src/qtpromise/qpromise.h>

using namespace std;
using namespace Catch;
using namespace QtPromise;

TEST_CASE("Reload app if config changed", "[app_reloading]")
{
    QString tmpFileName;
    QTemporaryFile file;
    file.open();
    tmpFileName = file.fileName();
    copyFile(getResourceFilePath("config.yml"), tmpFileName);

    REQUIRE_NOTHROW(runWithSigner(tmpFileName, [&](const SignerRunContextPtr& ctx, QNetworkAccessManager& manager) {
        QNetworkRequest request(QUrl(ctx->baseUrl + "/debug/protected"));
        setDefaultBasicAuth(request);

        REQUIRE_NOTHROW(awaitAndCheckForSuccess(manager.get(request)));
        copyFile(getResourceFilePath("broken_config.yml"), tmpFileName);

        waitForTrue([&]() {
            auto finishedReply = await(makePromise(manager.get(request)));
            auto status = finishedReply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            return status == 0;
        });

        copyFile(getResourceFilePath("changed_config.yml"), tmpFileName);

        waitForTrue([&]() {
            auto finishedReply = await(makePromise(manager.get(request)));
            auto status = finishedReply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            return status == 403;
        });

        auto result = ctx->shutdown();
        REQUIRE(result.stdout.contains("<175ee037> Reload application"));
    }));
}

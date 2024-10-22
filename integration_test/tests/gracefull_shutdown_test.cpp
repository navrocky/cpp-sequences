// clazy:excludeall=non-pod-global-static

#include <memory>
#include <signal.h>

#include <QDebug>
#include <QNetworkReply>

#include "../tools.h"
#include <lib/3rdparty/catch/catch.hpp>
#include <lib/3rdparty/qtpromise/src/qtpromise/qpromise.h>
#include <lib/test/await.h>

using namespace std;
using namespace Catch;
using namespace QtPromise;
using Catch::Matchers::Contains;

TEST_CASE("Gracefull shutdown when idle", "[shutdown]")
{
    auto runTest = [](int signal, const char* sigName) {
        runWithApp([signal, sigName]() {
            QNetworkAccessManager manager;
            auto ctx = runSigner(manager);

            kill(ctx->proc->processId(), signal);

            auto result = await(ctx->resultPromise);

            REQUIRE(result.exitStatus == QProcess::NormalExit);
            REQUIRE(result.exitCode == 0);
            REQUIRE(result.stdout.contains(QString("<6583f7d9> Signal handled: %1").arg(sigName)));
            REQUIRE(result.stdout.contains("<139758e4> Close HTTP server"));
            REQUIRE(result.stdout.contains("<26bc7616> Close application"));
            REQUIRE(result.stdout.contains("<421f55d8> Application exited"));
        });
    };

    SECTION("with SIGTERM") { runTest(SIGTERM, "SIGTERM"); }
    SECTION("with SIGINT") { runTest(SIGINT, "SIGINT"); }
}

void sendLongRequest(QNetworkAccessManager& manager, const QString& baseUrl, int durationMs)
{
    auto reply
        = manager.get(QNetworkRequest(QUrl(QString("%1/debug/long_request?duration=%2").arg(baseUrl).arg(durationMs))));
    QObject::connect(reply, &QNetworkReply::finished, reply, &QNetworkReply::deleteLater);
}

TEST_CASE("Gracefull shutdown when handle requests", "[shutdown]")
{
    runWithApp([]() {
        QNetworkAccessManager manager;
        auto ctx = runSigner(manager, { .shutdownTimeout = 500 });

        sendLongRequest(manager, ctx->baseUrl, 300);
        pause(100);
        kill(ctx->proc->processId(), SIGTERM);

        auto result = await(ctx->resultPromise, 1000);

        REQUIRE(result.exitStatus == QProcess::NormalExit);
        REQUIRE(result.exitCode == 0);
        REQUIRE(result.stdout.contains("<6583f7d9> Signal handled: SIGTERM"));
        REQUIRE(result.stdout.contains("<139758e4> Close HTTP server"));
        REQUIRE(result.stdout.contains("<ce120e9b> Shutdown started"));
        REQUIRE(result.stdout.contains("<81769003> All requests finished"));
        REQUIRE(result.stdout.contains("<26bc7616> Close application"));
        REQUIRE(result.stdout.contains("<421f55d8> Application exited"));
    });
}

TEST_CASE("Gracefull shutdown with timeout when handle requests", "[shutdown]")
{
    runWithApp([]() {
        QNetworkAccessManager manager;
        auto ctx = runSigner(manager, { .shutdownTimeout = 100 });

        sendLongRequest(manager, ctx->baseUrl, 10000);

        pause(100);

        kill(ctx->proc->processId(), SIGTERM);

        auto result = await(ctx->resultPromise, 500);

        REQUIRE(result.exitStatus == QProcess::NormalExit);
        REQUIRE(result.exitCode == 1);
        auto stdout = result.stdout.toStdString();
        auto stderr = result.stderr.toStdString();
        REQUIRE_THAT(stdout, Contains("<6583f7d9> Signal handled: SIGTERM"));
        REQUIRE_THAT(stdout, Contains("<139758e4> Close HTTP server"));
        REQUIRE_THAT(stdout, Contains("<ce120e9b> Shutdown started"));
        REQUIRE_THAT(stderr, Contains("<d0f22e85> Timeout reached"));
    });
}

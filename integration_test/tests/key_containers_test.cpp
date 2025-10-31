// clazy:excludeall=non-pod-global-static

#include <QHttpMultiPart>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>

#include <lib/3rdparty/catch/catch.hpp>
#include <lib/core/http_client_tools.h>
#include <lib/core/id_generator.h>
#include <lib/key_containers/key_containers.h>
#include <lib/test/await.h>

#include "../tools.h"

struct UploadOptions {
    QString name;
    QString alias;
    QString group;
    QString metadata;
    KeyContainers::NewKeyContainerFiles files;
    QString username;
    QString password;
};

QNetworkReply* execUploadRequest(const QString& baseUrl, QNetworkAccessManager& manager, UploadOptions opts)
{
    if (opts.name.isEmpty()) {
        opts.name = Core::UuidIdGenerator().generate();
    }
    if (opts.files.empty()) {
        opts.files = {
            { .name = "key.pem", .body = readResource("key.pem") },
            { .name = "cert.pem", .body = readResource("cert.pem") },
        };
    }

    auto mp = new QHttpMultiPart(QHttpMultiPart::FormDataType);
    addFormDataStringParameter(mp, "name", opts.name);
    for (const auto& f : opts.files) {
        addFormDataFileParameter(mp, "file", f.name, f.body);
    }

    QNetworkRequest request(QUrl(baseUrl + "/v3/key_containers"));

    if (!opts.username.isEmpty()) {
        Core::setBasicAuth(request, opts.username, opts.password);
    } else {
        setDefaultBasicAuth(request);
    }

    auto reply = manager.post(request, mp);
    mp->setParent(reply);

    await(makePromise(reply));

    return reply;
}

TEST_CASE("Upload key container", "[key_containers]")
{
    SECTION("successful as admin user")
    {
        runWithSigner("config.yml", [](const SignerRunContextPtr& ctx, QNetworkAccessManager& manager) {
            auto reply = execUploadRequest(ctx->baseUrl, manager, {});

            reply = checkForSuccess(reply);
            auto replyObj = QJsonDocument::fromJson(reply->readAll()).object();
            REQUIRE(isValidId(replyObj["id"].toString()));
        });
    }
    SECTION("unsuccessful as invalid user")
    {
        runWithSigner("config.yml", [](const SignerRunContextPtr& ctx, QNetworkAccessManager& manager) {
            auto reply = execUploadRequest(ctx->baseUrl, manager, { .username = "user" });

            REQUIRE(reply->error() == QNetworkReply::ContentAccessDenied);
        });
    }

    SECTION("unsuccessful because of lack permissions")
    {
        runWithSigner("config.yml", [](const SignerRunContextPtr& ctx, QNetworkAccessManager& manager) {
            auto reply = execUploadRequest(ctx->baseUrl, manager, { .username = "signer", .password = "123456" });

            REQUIRE(reply->error() == QNetworkReply::ContentAccessDenied);
        });
    }
}

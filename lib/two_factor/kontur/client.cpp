#include "client.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QUrlQuery>

#include <lib/core/http_client_tools.h>
#include <lib/core/qvariant_walker.h>
#include <lib/core/sync_http_client.h>

CLASS_LOGGER(TwoFactor::Kontur::Client)

using namespace Core;

namespace TwoFactor {
namespace Kontur {
namespace {
Client::UserInfoResponse::Status strToUserInfoStatus(const QString& s)
{
    if (s == "prepared")
        return Client::UserInfoResponse::Status::PREPARED;
    if (s == "need_prepare")
        return Client::UserInfoResponse::Status::NEED_PREPARE;
    throw Core::IllegalArgumentException(QString("<9ffa9f9e> Unsupported status value: %1").arg(s));
}

Client::VerificationStatusResponse::Status strToVerificationStatus(const QString& s)
{
    if (s == "Accepted")
        return Client::VerificationStatusResponse::Status::ACCEPTED;
    if (s == "Rejected")
        return Client::VerificationStatusResponse::Status::REJECTED;
    if (s == "InProcess")
        return Client::VerificationStatusResponse::Status::IN_PROCESS;
    throw Core::IllegalArgumentException(QString("<4118f760> Unsupported status value: %1").arg(s));
}
}

Client::Client(Opts&& opts)
    : opts_(std::move(opts))
{
    auto baseUrl = opts_.baseUrl.toString();
    Core::logInit(log, "<1e090e21>", { LOG_VAR(baseUrl) });
}

Client::VerificationStatusResponse Client::getVerificationStatus(const ContextPtr& ctx, const Id& verificationId)
{
    auto reply
        = opts_.httpClient->get(ctx, createRequest(QUrl(QString("/api/mfa/verification/%1").arg(verificationId))));
    auto json = getJsonFromReply(*reply);
    auto w = QVariantWalker(json);
    return VerificationStatusResponse {
        .status = strToVerificationStatus(w["status"].required<QString>()),
    };
}

QNetworkRequest Client::createRequest(const QUrl& url)
{
    QNetworkRequest request(opts_.baseUrl.resolved(url));
    request.setRawHeader("X-Kontur-Apikey", opts_.apiKey.toUtf8());
    return request;
}

Client::VerificationResponse Client::execNotificationVerification(const ContextPtr& ctx, const Id& konturUserId)
{
    QJsonObject o;
    o["userId"] = konturUserId;
    auto json = QJsonDocument(o).toJson();

    auto request = createRequest(QUrl("/api/mfa/notification-verification"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    auto reply = opts_.httpClient->post(ctx, request, json);

    auto w = QVariantWalker(getJsonFromReply(*reply));
    return VerificationResponse {
        .verificationId = w["verificationId"].required<Id>(),
    };
}

Client::UserInfoResponse Client::getUserInfo(const ContextPtr& ctx, const QString& login, const QString& domain)
{
    QUrlQuery query;
    query.addQueryItem("Login", login);
    query.addQueryItem("Domain", domain);
    // query.addQueryItem("AllowedFactors", opts.domain);
    QUrl url("/api/mfa/user-info");
    url.setQuery(query);

    auto reply = opts_.httpClient->get(ctx, createRequest(url));

    auto json = getJsonFromReply(*reply);
    auto w = QVariantWalker(json);
    return UserInfoResponse {
        .status = strToUserInfoStatus(w["status"].required<QString>()),
        .userId = w["userId"].required<Id>(),
    };
}

}
}

#pragma once

#include <QNetworkRequest>
#include <QUrl>

#include <lib/core/definitions.h>
#include <lib/core/promise.h>
#include <lib/core/types.h>

namespace TwoFactor {
namespace Kontur {

class Client {
public:
    struct Opts {
        /// Базовый URL Контур API
        QUrl baseUrl;
        /// API ключ для доступа в Контур API
        QString apiKey;

        Core::SyncHttpClientNNPtr httpClient;
    };

    Client(Opts&& opts);

    struct UserInfoResponse {
        enum class Status {
            PREPARED,
            NEED_PREPARE,
        };

        Status status;
        Id userId;
    };
    UserInfoResponse getUserInfo(const ContextPtr& ctx, const QString& login, const QString& domain);

    struct VerificationResponse {
        Id verificationId;
    };
    VerificationResponse execNotificationVerification(const ContextPtr& ctx, const Id& konturUserId);

    struct VerificationStatusResponse {
        enum class Status {
            ACCEPTED,
            REJECTED,
            IN_PROCESS,
        };

        Status status;
    };
    VerificationStatusResponse getVerificationStatus(const ContextPtr& ctx, const Id& verificationId);

private:
    QNetworkRequest createRequest(const QUrl& url);
    Opts opts_;
};

}
}

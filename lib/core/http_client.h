#pragma once

#include <QNetworkAccessManager>
#include <QString>
#include <QUrl>

#include "http_client_tools.h"
#include "not_null.h"
#include "promise.h"

namespace Core {

class HttpClient {
public:
    struct Opts {
        NotNullPtr<QNetworkAccessManager> networkAccessManager;
        bool logRequests = false;
        bool logResponses = false;
    };

    HttpClient(Opts&& opts);

    Promise<ReplyPtr> get(const ContextPtr& ctx, const QNetworkRequest& request) const;
    Promise<ReplyPtr> post(const ContextPtr& ctx, const QNetworkRequest& request, const QByteArray& data) const;

    Promise<ReplyPtr> sendRequest(const ContextPtr& ctx, const QNetworkAccessManager::Operation& operation,
        const QNetworkRequest& request, QIODevice* data = nullptr) const;
    Promise<ReplyPtr> sendRequest(const ContextPtr& ctx, const QNetworkAccessManager::Operation& operation,
        const QNetworkRequest& request, const QByteArray& data) const;

private:
    Opts opts;
};

}

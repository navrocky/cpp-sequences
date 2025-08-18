#pragma once

#include <QString>
#include <QUrl>

#include "http_client_tools.h"
#include "not_null.h"

class QNetworkAccessManager;
class QNetworkRequest;

namespace Core {

class SyncHttpClient {
public:
    struct Opts {
        bool logRequests = false;
        bool logResponses = false;
    };

    SyncHttpClient(Opts&& opts);

    ReplyPtr get(const ContextPtr& ctx, const QNetworkRequest& request) const;
    ReplyPtr post(const ContextPtr& ctx, const QNetworkRequest& request, const QByteArray& data) const;

    ReplyPtr sendRequest(const ContextPtr& ctx, const QNetworkAccessManager::Operation& operation,
        const QNetworkRequest& request, QIODevice* data = nullptr) const;
    ReplyPtr sendRequest(const ContextPtr& ctx, const QNetworkAccessManager::Operation& operation,
        const QNetworkRequest& request, const QByteArray& data) const;

private:
    Opts opts;
};

}

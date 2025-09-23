#include "sync_http_client.h"

#include <QBuffer>
#include <QEventLoop>

#include <lib/core/exception.h>

CLASS_LOGGER(SyncHttpClient)

namespace Core {
namespace {
QNetworkReply* sendNetworkRequest(QNetworkAccessManager& nam, const QNetworkAccessManager::Operation& operation,
    const QNetworkRequest& request, QIODevice* data)
{
    switch (operation) {
        case QNetworkAccessManager::GetOperation:
            return nam.get(request);
        case QNetworkAccessManager::HeadOperation:
            return nam.head(request);
        case QNetworkAccessManager::DeleteOperation:
            return nam.deleteResource(request);
        case QNetworkAccessManager::PostOperation:
            return nam.post(request, data);
        case QNetworkAccessManager::PutOperation:
            return nam.put(request, data);
        case QNetworkAccessManager::CustomOperation:
        case QNetworkAccessManager::UnknownOperation:
            throw Core::InternalErrorException("<5d649e84> Operation unsupported");
    }
    throw Core::InternalErrorException("<bbd5c249>");
}
}

SyncHttpClient::SyncHttpClient(Opts&& opts)
    : opts(std::move(opts))
{
}

ReplyPtr SyncHttpClient::get(const ContextPtr& ctx, const QNetworkRequest& request) const
{
    return sendRequest(ctx, QNetworkAccessManager::GetOperation, request);
}

ReplyPtr SyncHttpClient::post(const ContextPtr& ctx, const QNetworkRequest& request, const QByteArray& data) const
{
    return sendRequest(ctx, QNetworkAccessManager::PostOperation, request, data);
}

ReplyPtr SyncHttpClient::sendRequest(const ContextPtr& ctx, const QNetworkAccessManager::Operation& operation,
    const QNetworkRequest& request, QIODevice* data) const
{
    if (opts.logRequests)
        logHttpRequest(log, ctx, "<c9f92d1c>", operation, request);

    auto nam = QNetworkAccessManagerPtr(new QNetworkAccessManager(), [](auto p) { p->deleteLater(); });

    auto reply = sendNetworkRequest(*nam, operation, request, data);
    auto replyPtr = makeShared<HttpReply>(reply, nam);

    // Ждем окончания выполнения запроса
    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();

    if (opts.logResponses)
        logHttpResponse(log, ctx, "<43195c18>", *replyPtr);

    checkReplyForError(reply);

    return replyPtr;
}

ReplyPtr SyncHttpClient::sendRequest(const ContextPtr& ctx, const QNetworkAccessManager::Operation& operation,
    const QNetworkRequest& request, const QByteArray& data) const
{
    auto dataCopy = data;
    QBuffer buf(&dataCopy);
    return sendRequest(ctx, operation, request, &buf);
}
}

#include "http_client.h"

#include <QBuffer>
#include <QNetworkAccessManager>

#include <lib/core/logger.h>

CLASS_LOGGER(HttpClient)

namespace Core {

HttpClient::HttpClient(Opts&& opts)
    : opts(std::move(opts))
{
}

Promise<ReplyPtr> HttpClient::get(const ContextPtr& ctx, const QNetworkRequest& request) const
{
    return sendRequest(ctx, QNetworkAccessManager::GetOperation, request);
}

Promise<ReplyPtr> HttpClient::post(const ContextPtr& ctx, const QNetworkRequest& request, const QByteArray& data) const
{
    return sendRequest(ctx, QNetworkAccessManager::PostOperation, request, data);
}

Promise<ReplyPtr> HttpClient::sendRequest(const ContextPtr& ctx, const QNetworkAccessManager::Operation& operation,
    const QNetworkRequest& request, QIODevice* data) const
{
    if (opts.logRequests)
        logHttpRequest(log, ctx, "<580e9ff4>", operation, request, QByteArray(), 2048);
    auto logResponses = opts.logResponses;
    QByteArray verb = qNetworkOperationToString(operation).toUtf8();
    return promisify(opts.networkAccessManager->sendCustomRequest(request, verb, data))
        .then([ctx, logResponses](ReplyPtr reply) {
            if (logResponses)
                logHttpResponse(log, ctx, "<60c7670d>", *reply);
            return reply;
        });
}

Promise<ReplyPtr> HttpClient::sendRequest(const ContextPtr& ctx, const QNetworkAccessManager::Operation& operation,
    const QNetworkRequest& request, const QByteArray& data) const
{
    auto dataCopy = data;
    QBuffer buf(&dataCopy);
    return sendRequest(ctx, operation, request, &buf);
}

}

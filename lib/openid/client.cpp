#include "client.h"

#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>

#include <lib/core/class_logger.h>
#include <lib/core/context.h>
#include <lib/core/exception.h>
#include <lib/core/http_client_tools.h>
#include <lib/core/json_tools.h>
#include <lib/core/logger.h>
#include <lib/core/qvariant_walker.h>
#include <lib/core/std_tools.h>

using namespace Core;

CLASS_LOGGER(HttpClient)

namespace OpenId {

Client::~Client() { }

HttpClient::HttpClient(Opts&& opts)
    : opts(std::move(opts))
{
    logInit(log, "<c4abd828>", {});
}

Promise<ConfigurationNNPtr> HttpClient::getConfiguration(const ContextPtr& ctx, const QString& url)
{
    QNetworkRequest request(url);
    logHttpRequest(log, ctx, "<580e9ff4>", QNetworkAccessManager::GetOperation, request);
    return promisify(opts.networkAccessManager->get(request)).then([ctx](ReplyPtr reply) {
        logHttpResponse(log, ctx, "<60c7670d>", *reply);
        return Configuration::fromVariant(getJsonFromReply(reply.get()));
    });
}

Promise<Keys> HttpClient::getKeys(const ContextPtr& ctx, const QString& url)
{
    QNetworkRequest request(url);
    logHttpRequest(log, ctx, "<057c975b>", QNetworkAccessManager::GetOperation, request);
    return promisify(opts.networkAccessManager->get(request)).then([ctx](ReplyPtr reply) {
        logHttpResponse(log, ctx, "<a801aad0>", *reply);
        return QVariantWalker(getJsonFromReply(reply.get()))["keys"].mapList(
            [](const auto& w) { return Key::fromWalker(w); });
    });
}

}

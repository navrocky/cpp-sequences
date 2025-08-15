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

HttpClient::HttpClient(Opts&& o)
    : opts(std::move(o))
    , client(Core::HttpClient::Opts {
          .networkAccessManager = opts.networkAccessManager,
          .logRequests = true,
          .logResponses = true,
      })
{
    logInit(log, "<c4abd828>", {});
}

Promise<ConfigurationNNPtr> HttpClient::getConfiguration(const ContextPtr& ctx, const QString& url)
{
    return client.get(ctx, QNetworkRequest(QUrl(url))).then([ctx](ReplyPtr reply) {
        return Configuration::fromVariant(getJsonFromReply(*reply));
    });
}

Promise<Keys> HttpClient::getKeys(const ContextPtr& ctx, const QString& url)
{
    return client.get(ctx, QNetworkRequest(QUrl(url))).then([ctx](ReplyPtr reply) {
        return QVariantWalker(getJsonFromReply(*reply))["keys"].mapList(
            [](const auto& w) { return Key::fromWalker(w); });
    });
}

}

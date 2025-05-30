#include "client.h"

#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>

#include <lib/core/exception.h>
#include <lib/core/http_client_tools.h>
#include <lib/core/json_tools.h>
#include <lib/core/qvariant_walker.h>
#include <lib/core/std_tools.h>

using namespace Core;

namespace OpenId {

Client::~Client() { }

HttpClient::HttpClient(Opts&& opts)
    : opts(std::move(opts))
{
}

Promise<ConfigurationNNPtr> HttpClient::getConfiguration(const QString& url)
{
    return promisify(opts.networkAccessManager->get(QNetworkRequest(url))).then([](ReplyPtr reply) {
        return Configuration::fromVariant(getJsonFromReply(reply.get()));
    });
}

Promise<Keys> HttpClient::getKeys(const QString& url)
{
    return promisify(opts.networkAccessManager->get(QNetworkRequest(url))).then([](ReplyPtr reply) {
        return QVariantWalker(getJsonFromReply(reply.get()))["keys"].mapList(
            [](const auto& w) { return Key::fromWalker(w); });
    });
}

}

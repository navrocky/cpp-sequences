#include "client.h"

#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>

#include <lib/core/exception.h>
#include <lib/core/json_tools.h>
#include <lib/core/qvariant_walker.h>
#include <lib/core/std_tools.h>

namespace OpenId {

using ReplyPtr = std::shared_ptr<QNetworkReply>;

Promise<ReplyPtr> promisify(QNetworkReply* reply)
{
    return QtPromise::connect(reply, &QNetworkReply::finished).then([reply]() {
        if (reply->error() != QNetworkReply::NetworkError::NoError)
            throw Core::InternalErrorException(QString("<944bca94> Network error: %1").arg(reply->errorString()));
        return QtPromise::resolve(ReplyPtr(reply, [](auto r) { r->deleteLater(); }));
    });
}

QVariant getJsonFromReply(QNetworkReply* reply)
{
    auto contentType = reply->header(QNetworkRequest::KnownHeaders::ContentTypeHeader).toString();
    if (!contentType.contains("application/json"))
        throw Core::InternalErrorException(QString("<55be56d2> Invalid content type: %1").arg(contentType));

    auto data = reply->readAll();

    return Core::Json::parseDocument(data).toVariant();
}

Client::~Client() { }

HttpClient::HttpClient()
    : httpClient(new QNetworkAccessManager(this))
{
}

Promise<ConfigurationNNPtr> HttpClient::getConfiguration(const QString& url)
{
    return promisify(httpClient->get(QNetworkRequest(url))).then([](ReplyPtr reply) {
        return Configuration::fromVariant(getJsonFromReply(reply.get()));
    });
}

Promise<Keys> HttpClient::getKeys(const QString& url)
{
    return promisify(httpClient->get(QNetworkRequest(url))).then([](ReplyPtr reply) {
        return Core::QVariantWalker(getJsonFromReply(reply.get()))["keys"].mapList(
            [](const auto& w) { return Key::fromWalker(w); });
    });
}

}

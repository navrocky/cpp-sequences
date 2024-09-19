#include "http_client.h"

#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>

#include <lib/core/exception.h>
#include <lib/core/json_tools.h>
#include <lib/core/qvariant_walker.h>
#include <lib/core/std_tools.h>

namespace OpenId {

HttpClient::HttpClient(const QString& configurationUrl)
    : configurationUrl(configurationUrl)
    , httpClient(new QNetworkAccessManager(this))
{
}

QtPromise::QPromise<Configuration> HttpClient::getConfiguration()
{
    QNetworkRequest request(configurationUrl);
    auto reply = httpClient->get(request);
    return QtPromise::connect(reply, &QNetworkReply::finished).then([reply, this]() {
        reply->deleteLater();
        return Configuration::fromVariant(getJsonFromReply(reply));
    });
}

QtPromise::QPromise<Keys> HttpClient::getKeys(const Configuration& conf)
{
    QNetworkRequest request(conf.jwksUri);
    auto reply = httpClient->get(request);
    return QtPromise::connect(reply, &QNetworkReply::finished).then([reply, this]() {
        reply->deleteLater();
        return Core::QVariantWalker(getJsonFromReply(reply)).walk("keys").mapList<Key>([](const auto& w) {
            return Key::fromWalker(w);
        });
    });
}

QVariant HttpClient::getJsonFromReply(QNetworkReply* reply)
{
    if (reply->error() != QNetworkReply::NetworkError::NoError)
        throw Core::InternalErrorException(QString("<944bca94> Network error: %1").arg(reply->errorString()));

    auto contentType = reply->header(QNetworkRequest::KnownHeaders::ContentTypeHeader).toString();
    if (!contentType.contains("application/json"))
        throw Core::InternalErrorException(QString("<55be56d2> Invalid content type: %1").arg(contentType));

    auto data = reply->readAll();

    return Core::Json::parseDocument(data).toVariant();
}
}

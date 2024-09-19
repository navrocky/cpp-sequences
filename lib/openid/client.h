#pragma once

#include <QNetworkAccessManager>
#include <QObject>

#include <lib/core/promise.h>

#include "configuration.h"

namespace OpenId {

class Client {
public:
    virtual ~Client();
    virtual Promise<ConfigurationPtr> getConfiguration(const QString& url) = 0;
    virtual Promise<Keys> getKeys(const QString& url) = 0;
};

class HttpClient : public QObject, public Client {
    Q_OBJECT
public:
    HttpClient();

    Promise<ConfigurationPtr> getConfiguration(const QString& url) override;
    Promise<Keys> getKeys(const QString& url) override;

private:
    QVariant getJsonFromReply(QNetworkReply* reply);

    QNetworkAccessManager* httpClient;
};

}

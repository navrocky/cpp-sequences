#pragma once

#include <QNetworkAccessManager>
#include <QObject>

#include "client.h"

namespace OpenId {

class HttpClient : public QObject, public Client {
    Q_OBJECT
public:
    HttpClient(const QString& configurationUrl);

    QtPromise::QPromise<Configuration> getConfiguration() override;
    QtPromise::QPromise<Keys> getKeys(const Configuration& conf) override;

private:
    QVariant getJsonFromReply(QNetworkReply* reply);

    QString configurationUrl;
    QNetworkAccessManager* httpClient;
};

}

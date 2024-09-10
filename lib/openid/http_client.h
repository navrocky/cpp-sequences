#pragma once

#include <QObject>

#include "client.h"

namespace OpenId {

class HttpClient : public QObject, public Client {
    Q_OBJECT
public:
    HttpClient(const QString& configurationUrl);

    QtPromise::QPromise<Configuration> getConfiguration() override;
    QtPromise::QPromise<Configuration> getKeys(const Configuration& conf) override;

private:
    QString configurationUrl;
};

}

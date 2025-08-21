#pragma once

#include <QNetworkAccessManager>
#include <QObject>

#include <lib/core/definitions.h>
#include <lib/core/promise.h>
#include <lib/core/http_client.h>

#include "configuration.h"

namespace OpenId {

class Client {
public:
    virtual ~Client();
    virtual Promise<ConfigurationNNPtr> getConfiguration(const ContextPtr& ctx, const QString& url) = 0;
    virtual Promise<Keys> getKeys(const ContextPtr& ctx, const QString& url) = 0;
};

class HttpClient : public Client {
public:
    struct Opts {
        NotNullPtr<QNetworkAccessManager> networkAccessManager;
    };
    HttpClient(Opts&& opts);

    Promise<ConfigurationNNPtr> getConfiguration(const ContextPtr& ctx, const QString& url) override;
    Promise<Keys> getKeys(const ContextPtr& ctx, const QString& url) override;

private:
    Opts opts;
    Core::HttpClient client;
};

}

#pragma once

#include <memory>

#include <QString>

#include <lib/core/options.h>

#include "definitions.h"

class HttpServer;

namespace HTTP {

class Server {
public:
    Server(const Core::Options& opts, const RequestHandlerPtr& requestHandler);

    int getPort() const { return port; }
    const std::shared_ptr<HttpServer>& getServer() const { return server; }

    bool isSslEnabled() const { return sslEnabled; }

private:
    std::shared_ptr<HttpServer> server;
    RequestHandlerPtr requestHandler;
    int port;
    bool sslEnabled;
};

}

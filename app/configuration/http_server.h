#pragma once

#include <memory>

#include <QString>

#include <common/definitions.h>
#include <common/options.h>

class HttpServer;
class RequestHandler;

namespace Configuration {

class HttpServer {
public:
    HttpServer(const Options& opts, const RequestHandlerPtr& requestHandler);

    int getPort() const { return port; }
    const std::shared_ptr<::HttpServer>& getServer() const { return server; }

private:
    std::shared_ptr<::HttpServer> server;
    std::shared_ptr<::RequestHandler> requestHandler;
    int port;
};

}

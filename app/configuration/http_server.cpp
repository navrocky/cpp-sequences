#include "http_server.h"

#include <QLoggingCategory>
#include <QUuid>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#include <lib/3rdparty/http-server/httpServer.h>
#include <lib/3rdparty/http-server/httpServerConfig.h>
#pragma GCC diagnostic pop

#include <common/request_handler.h>
#include <lib/core/exception.h>

namespace {
Q_LOGGING_CATEGORY(log, "HttpServer")
}

namespace Configuration {

QString generateRequestId(HttpRequest* request)
{
    QString requestId;
    if (request->header("X-Request-Id", &requestId))
        return QString("{%1}").arg(requestId);
    else
        return QUuid::createUuid().toString().replace('-', "");
}

HttpServer::HttpServer(const Options& opts, const RequestHandlerPtr& requestHandler)
    : requestHandler(requestHandler)
{
    port = opts.getOrDefault("port", 8505);

    HttpServerConfig serverConfig;
    serverConfig.port = port;
    serverConfig.requestTimeout = 20;
    serverConfig.verbosity = HttpServerConfig::Verbose::Info;
    serverConfig.requestIdGenerator = &generateRequestId;
    serverConfig.maxRequestSize = opts.getOrDefault("maxRequestSize", 1024 * 1024);
    serverConfig.maxMultipartSize = opts.getOrDefault("maxMultipartSize", 10 * 1024 * 1024);
    serverConfig.responseTimeout = opts.getOrDefault("responseTimeout", 5 * 60);
    serverConfig.maxConnections = opts.getOrDefault("maxConnections", 200);
    qCDebug(log) << "<1f3b16a1> Initialized: max incoming request size:" << serverConfig.maxRequestSize
                 << "bytes, max multipart request size:" << serverConfig.maxMultipartSize;

    server = std::make_shared<::HttpServer>(serverConfig, requestHandler.get());
    if (!server->listen())
        throw Core::InternalErrorException(QString("<0499f9b8> Cannot start server on port: %1").arg(port));
}

}

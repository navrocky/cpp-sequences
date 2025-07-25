#include "server.h"

#include <QLoggingCategory>
#include <QUuid>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#include <lib/3rdparty/http-server/httpServer.h>
#include <lib/3rdparty/http-server/httpServerConfig.h>
#pragma GCC diagnostic pop

#include <http/request_handler.h>
#include <lib/core/exception.h>
#include <lib/core/logger.h>
#include <lib/core/request_id.h>

namespace {
Q_LOGGING_CATEGORY(log, "HTTP::Server")

void checkFileExists(const QString& name, const QString& file)
{
    if (!file.isEmpty() && !QFile(file).exists())
        throw Core::IllegalArgumentException(
            QString("<462a9671> File \"%1\" not found for config key \"%2\"").arg(file, name));
}

}

namespace HTTP {

QString generateRequestId(HttpRequest* request)
{
    QString requestId;
    if (request->header("X-Request-Id", &requestId))
        return requestId;
    else
        return Core::RequestId::generate().getId();
}

Server::Server(const Config::ConfigNode& opts, const RequestHandlerPtr& requestHandler)
    : requestHandler(requestHandler)
{
    port = opts["port"].getOrDefault(8505);

    HttpServerConfig serverConfig;
    serverConfig.port = port;
    serverConfig.requestTimeout = opts["requestTimeout"].getOrDefault(20);
    serverConfig.verbosity = HttpServerConfig::Verbose::Info;
    serverConfig.requestIdGenerator = &generateRequestId;
    serverConfig.maxRequestSize = opts["maxRequestSize"].getOrDefault(1024 * 1024);
    serverConfig.maxMultipartSize = opts["maxMultipartSize"].getOrDefault(10 * 1024 * 1024);
    serverConfig.responseTimeout = opts["responseTimeout"].getOrDefault(5 * 60);
    serverConfig.maxConnections = opts["maxConnections"].getOrDefault(200);
    auto sslOpts = opts["ssl"];
    serverConfig.sslCertPath = sslOpts["certPath"].getOrDefault(QString());
    checkFileExists("ssl.certPath", serverConfig.sslCertPath);
    serverConfig.sslKeyPath = sslOpts["keyPath"].getOrDefault(QString());
    checkFileExists("ssl.keyPath", serverConfig.sslKeyPath);
    serverConfig.sslKeyPassPhrase = sslOpts["keyPassPhrase"].getOrDefault(QString()).toUtf8();

    sslEnabled = !serverConfig.sslCertPath.isEmpty();

    Core::logInit(log, "<1f3b16a1>",
        {
            LOG_VAR(port),
            LOG_VAR(serverConfig.maxRequestSize),
            LOG_VAR(serverConfig.maxMultipartSize),
            LOG_VAR(serverConfig.responseTimeout),
            LOG_VAR(serverConfig.maxConnections),
            LOG_VAR(serverConfig.requestTimeout),
            LOG_VAR(serverConfig.sslCertPath),
            LOG_VAR(serverConfig.sslKeyPath),
        });

    server = std::make_shared<::HttpServer>(serverConfig, requestHandler.get());
    if (!server->listen())
        throw Core::InternalErrorException(QString("<0499f9b8> Cannot start server on port: %1").arg(port));
}

}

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

namespace {
Q_LOGGING_CATEGORY(log, "HttpServer")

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
        return QString("{%1}").arg(requestId);
    else
        return QUuid::createUuid().toString().replace('-', "");
}

Server::Server(const Core::Options& opts, const RequestHandlerPtr& requestHandler)
    : requestHandler(requestHandler)
{
    port = opts.getOrDefault("port", 8505);

    HttpServerConfig serverConfig;
    serverConfig.port = port;
    serverConfig.requestTimeout = opts.getOrDefault("requestTimeout", 20);
    serverConfig.verbosity = HttpServerConfig::Verbose::Info;
    serverConfig.requestIdGenerator = &generateRequestId;
    serverConfig.maxRequestSize = opts.getOrDefault("maxRequestSize", 1024 * 1024);
    serverConfig.maxMultipartSize = opts.getOrDefault("maxMultipartSize", 10 * 1024 * 1024);
    serverConfig.responseTimeout = opts.getOrDefault("responseTimeout", 5 * 60);
    serverConfig.maxConnections = opts.getOrDefault("maxConnections", 200);
    auto sslOpts = opts.getGroup("ssl");
    serverConfig.sslCertPath = sslOpts.getOrDefault("certPath", QString());
    checkFileExists("ssl.certPath", serverConfig.sslCertPath);
    serverConfig.sslKeyPath = sslOpts.getOrDefault("keyPath", QString());
    checkFileExists("ssl.keyPath", serverConfig.sslKeyPath);
    serverConfig.sslKeyPassPhrase = sslOpts.getOrDefault("keyPassPhrase", QString()).toUtf8();

    sslEnabled = !serverConfig.sslCertPath.isEmpty();

    qCDebug(log).nospace() << "<1f3b16a1> Initialized: port=" << port
                           << ", requestTimeout=" << serverConfig.requestTimeout
                           << ", maxRequestSize=" << serverConfig.maxRequestSize
                           << ", maxMultipartSize=" << serverConfig.maxMultipartSize
                           << ", ssl.certPath=" << serverConfig.sslCertPath
                           << ", ssl.keyPath=" << serverConfig.sslKeyPath;

    server = std::make_shared<::HttpServer>(serverConfig, requestHandler.get());
    if (!server->listen())
        throw Core::InternalErrorException(QString("<0499f9b8> Cannot start server on port: %1").arg(port));
}

}

#include <iostream>

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QLocale>
#include <QLoggingCategory>
#include <QTranslator>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#include <lib/3rdparty/http-server/httpServer.h>
#include <lib/3rdparty/http-server/httpServerConfig.h>
#pragma GCC diagnostic pop

#include <lib/core/config.h>
#include <lib/core/exception.h>
#include <lib/crypto/provider_factory.h>

#ifdef USE_CRYPTOPRO
#include <lib/crypto/cryptopro/provider.h>
#endif

#include "../config.h"
#include "banner.h"
#include "config_loader.h"
#include "request_handler.h"

using namespace std;
using namespace Core;

namespace {
Q_LOGGING_CATEGORY(logger, "main")
}

Crypto::ProviderPtr buildProvider(const Config& config, const Crypto::ProviderFactory& providers)
{
    auto provider = requireString(config, "provider");
    auto providerConfig = config[provider].toMap();
    return providers.build(provider, providerConfig);
}

QString getAppVersion()
{
    QStringList sl;
    sl << APP_VERSION << GIT_COMMIT_NUMBER << GIT_REVISION;
    QString buildVariant = BUILD_VARIANT;
    if (!buildVariant.isEmpty())
        sl << buildVariant;
    return sl.join("-");
}

int main(int argc, char* argv[])
{
    try {
        QCoreApplication app(argc, argv);
        QCoreApplication::setApplicationName("Signer");
        QCoreApplication::setApplicationVersion(getAppVersion());

        QTranslator translator;
        const QStringList uiLanguages = QLocale::system().uiLanguages();
        for (const QString& locale : uiLanguages) {
            const QString baseName = "signer_" + QLocale(locale).name();
            if (translator.load(":/i18n/" + baseName)) {
                app.installTranslator(&translator);
                break;
            }
        }

        QCommandLineParser parser;
        parser.setApplicationDescription("Provides REST API for crypto operations (signature, hash, cert info)");
        parser.addHelpOption();
        parser.addVersionOption();

        QCommandLineOption portOption(QStringList() << "p"
                                                    << "port",
            QCoreApplication::translate("main", "Bind on specified port. Default is: 8505"),
            QCoreApplication::translate("main", "port"));
        parser.addOption(portOption);

        QCommandLineOption configOption(QStringList() << "c"
                                                      << "config",
            QCoreApplication::translate("main", "Specify YAML config. Default is: ./config.yml"),
            QCoreApplication::translate("main", "config"));
        parser.addOption(configOption);

        parser.process(app);

        printBanner(QCoreApplication::applicationVersion());

        Config config;
        if (parser.isSet(configOption)) {
            config = loadConfig(parser.value(configOption));
        }

        Crypto::ProviderFactory providers;
#ifdef USE_CRYPTOPRO
        providers.reg<Crypto::CryptoPro::Provider>();
#endif

        auto provider = buildProvider(config, providers);

        unsigned int port = 0;
        if (parser.isSet(portOption))
            port = parser.value(portOption).toUInt();
        if (port == 0)
            port = optionalString(config, "port").toUInt();
        if (port == 0)
            port = 8505;

        HttpServerConfig serverConfig;
        serverConfig.port = port;
        serverConfig.requestTimeout = 20;
        serverConfig.verbosity = HttpServerConfig::Verbose::Info;

        RequestHandler handler(provider);
        HttpServer server(serverConfig, &handler);
        if (!server.listen())
            throw Core::Exception(QString("<0499f9b8> Cannot start server on port: %1").arg(port));

        qCInfo(logger) << "<a2518af6> Signer started on port:" << port;

        return app.exec();
    } catch (const std::exception& e) {
        qCCritical(logger) << "<e1999c7f> Application terminated with error:" << e.what();
        return 1;
    }
}

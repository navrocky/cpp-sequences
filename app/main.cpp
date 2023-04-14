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
#include <lib/crypto/openssl/provider.h>
#include <lib/crypto/provider_factory.h>

#ifdef USE_CRYPTOPRO
#include <lib/crypto/cryptopro/provider.h>
#endif

#include "common/request_handler.h"

#include "controllers/api_v2_controller.h"
#include "controllers/healthcheck_controller.h"
#include "controllers/main_page_controller.h"

#ifdef USE_DEBUG_TOOLS
#include "controllers/debug_controller.h"
#endif

#include "../config.h"
#include "banner.h"
#include "config_loader.h"
#include "graceful_shutdown.h"
#include "options.h"
#include "system_signal_handler.h"
#include "telemetry.h"

using namespace std;
using namespace Core;

namespace {
Q_LOGGING_CATEGORY(logger, "main")
}

Crypto::ProviderPtr buildProvider(const Options& opts, const Config& config, const Crypto::ProviderFactory& providers)
{
    auto providerName = opts.require<QString>("provider");
    auto providerConfig = config[providerName].toMap();
    auto provider = providers.build(providerName, providerConfig);
    qCInfo(logger) << "<697f3598> Use crypto provider:" << providerName;
    return provider;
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

        QCommandLineOption configOption(QStringList() << "c"
                                                      << "config",
            QCoreApplication::translate("main", "Specify YAML config. Default is: ./config.yml"),
            QCoreApplication::translate("main", "config"), "./config.yml");
        parser.addOption(configOption);

        parser.process(app);

        printBanner(QCoreApplication::applicationVersion());

        Config config = loadConfig(parser.value(configOption));
        Options opts("SIGNER_", config);

        Crypto::ProviderFactory providers;
        providers.reg<Crypto::OpenSSL::Provider>();
#ifdef USE_CRYPTOPRO
        providers.reg<Crypto::CryptoPro::Provider>();
#endif

        auto provider = buildProvider(opts, config, providers);

        auto port = opts.getOrDefault("port", 8505);

        HttpServerConfig serverConfig;
        serverConfig.port = port;
        serverConfig.requestTimeout = 20;
        serverConfig.verbosity = HttpServerConfig::Verbose::Info;

        TelemetryConfiguration telemetryConfiguration;

        RequestHandler requestHandler;

        HealthcheckController healthcheckController(&requestHandler);
        MainPageController mainPageController(&requestHandler);
        ApiV2Controller apiV2Controller(provider, &requestHandler);
#ifdef USE_DEBUG_TOOLS
        DebugController debugController(&requestHandler);
#endif

        telemetryConfiguration.configureRequestHandler(requestHandler);

        HttpServer server(serverConfig, &requestHandler);
        if (!server.listen())
            throw Core::Exception(QString("<0499f9b8> Cannot start server on port: %1").arg(port));

        SystemSignalHandler signalHandler(SystemSignalHandler::Term | SystemSignalHandler::Int);
        GracefulShutdown gracefulShutdown(server, requestHandler, opts.getOrDefault("shutdownTimeout", 10000));
        QObject::connect(&signalHandler, &SystemSignalHandler::onSignal, &gracefulShutdown,
            [&gracefulShutdown]() { gracefulShutdown.shutdown(); });

        qCInfo(logger) << "<a2518af6> Signer listening on port:" << port;

        int result = app.exec();

        qCInfo(logger) << "<421f55d8> Application exited with code:" << result;

        return result;
    } catch (const std::exception& e) {
        qCCritical(logger) << "<e1999c7f> Application terminated with error:" << e.what();
        return 1;
    }
}

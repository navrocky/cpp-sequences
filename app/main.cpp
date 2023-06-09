#include <iostream>

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QLocale>
#include <QLoggingCategory>
#include <QTranslator>
#include <QUuid>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#include <lib/3rdparty/http-server/httpServer.h>
#include <lib/3rdparty/http-server/httpServerConfig.h>
#pragma GCC diagnostic pop

#include <lib/core/config.h>
#include <lib/core/env_config_value_provider.h>
#include <lib/core/exception.h>
#include <lib/crypto/provider_factory.h>
#include <lib/xml/smev3_signer.h>
#ifdef USE_OPENSSL
#include <lib/crypto/openssl/provider.h>
#endif
#ifdef USE_CRYPTOPRO
#include <lib/crypto/cryptopro/provider.h>
#endif

#include "../config.h"
#include "common/banner.h"
#include "common/config_loader.h"
#include "common/graceful_shutdown.h"
#include "common/options.h"
#include "common/request_handler.h"
#include "common/system_signal_handler.h"
#include "configuration/http_server.h"
#include "configuration/logger.h"
#include "configuration/telemetry.h"
#include "controllers/api_v1_controller.h"
#include "controllers/api_v2_controller.h"
#include "controllers/healthcheck_controller.h"
#include "controllers/main_page_controller.h"
#include "controllers/static_controller.h"
#include "controllers/swagger_controller.h"

#ifdef USE_DEBUG_TOOLS
#include "controllers/debug_controller.h"
#endif

using namespace std;
using namespace Core;

namespace {
Q_LOGGING_CATEGORY(log, "Main")
}

Crypto::ProviderPtr buildProvider(
    const Options& opts, const ConfigNode& config, const Crypto::ProviderFactory& providers)
{
    auto providerName = opts.require<QString>("provider");
    auto providerConfig = config[providerName];
    auto provider = providers.build(providerName, providerConfig);
    qCInfo(log) << "<697f3598> Use crypto provider:" << providerName;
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
    Configuration::Logger loggerConfiguration;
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

        Options opts("SIGNER_", ConfigNode());

        ConfigValueProvidersPtr configValueProviders = std::make_shared<Core::ConfigValueProviders>();
        configValueProviders->add<EnvConfigValueProvider>();

        auto config = loadConfig(configValueProviders, parser.value(configOption));
        opts.setConfig(config);

        loggerConfiguration.applyConfig(opts);

        Crypto::ProviderFactory providers;

#ifdef USE_OPENSSL
        qCDebug(log) << "<8ed8f220> Init OpenSSL";
        providers.reg<Crypto::OpenSSL::Provider>();
#endif

#ifdef USE_CRYPTOPRO
        qCDebug(log) << "<aa888be7> Init CryptoPro CSP";
        providers.reg<Crypto::CryptoPro::Provider>();
#endif

        auto provider = buildProvider(opts, config, providers);

        Configuration::Telemetry telemetryConfiguration;

        auto requestHandler
            = std::make_shared<RequestHandler>(config["username"].reqStr(), config["password"].reqStr());

        auto smev3XmlSigner = std::make_shared<XML::Smev3Signer>(provider);

        HealthcheckController healthcheckController(requestHandler);
        MainPageController mainPageController(requestHandler);
        ApiV1Controller apiV1Controller(provider, requestHandler, smev3XmlSigner);
        ApiV2Controller apiV2Controller(provider, requestHandler, smev3XmlSigner);
#ifdef USE_DEBUG_TOOLS
        DebugController debugController(requestHandler);
#endif
        telemetryConfiguration.configureRequestHandler(requestHandler);

        Configuration::HttpServer serverConfiguration(opts, requestHandler);

        SystemSignalHandler signalHandler(SystemSignalHandler::Term | SystemSignalHandler::Int);

        GracefulShutdown gracefulShutdown(
            serverConfiguration.getServer(), requestHandler, opts.getOrDefault("shutdownTimeout", 10000));
        QObject::connect(&signalHandler, &SystemSignalHandler::onSignal, &gracefulShutdown,
            [&gracefulShutdown]() { gracefulShutdown.shutdown(); });

        // static controllers must be latest in initialization sequence
        SwaggerController swaggerController(requestHandler);
        StaticController staticController(requestHandler);

        qCInfo(log) << "<a2518af6> Signer listening on port:" << serverConfiguration.getPort();

        int result = app.exec();

        qCInfo(log) << "<421f55d8> Application exited with code:" << result;

        return result;
    } catch (const std::exception& e) {
        qCCritical(log) << "<e1999c7f> Application terminated with error:" << e.what();
        return 1;
    }
}

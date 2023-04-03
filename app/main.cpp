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

#include "../config.h"
#include "banner.h"
#include "config_loader.h"
#include "configuration/logger.h"
#include "configuration/telemetry.h"

using namespace std;
using namespace Core;

namespace {
Q_LOGGING_CATEGORY(log, "Main")
}

Crypto::ProviderPtr buildProvider(const Config& config, const Crypto::ProviderFactory& providers)
{
    auto providerName = requireString(config, "provider");
    auto providerConfig = config[providerName].toMap();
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

        Config config = loadConfig(parser.value(configOption));
        loggerConfiguration.applyConfig(config);

        Crypto::ProviderFactory providers;
        providers.reg<Crypto::OpenSSL::Provider>();
#ifdef USE_CRYPTOPRO
        providers.reg<Crypto::CryptoPro::Provider>();
#endif

        auto provider = buildProvider(config, providers);

        unsigned int port = optionalString(config, "port").toUInt();
        if (port == 0)
            port = 8505;

        HttpServerConfig serverConfig;
        serverConfig.port = port;
        serverConfig.requestTimeout = 20;
        serverConfig.verbosity = HttpServerConfig::Verbose::Info;
        serverConfig.requestIdGenerator = []() { return QUuid::createUuid().toString().replace('-', ""); };

        Configuration::Telemetry telemetryConfiguration;

        RequestHandler requestHandler;

        HealthcheckController healthcheckController(&requestHandler);
        MainPageController mainPageController(&requestHandler);
        ApiV2Controller apiV2Controller(provider, &requestHandler);

        telemetryConfiguration.configureRequestHandler(requestHandler);

        HttpServer server(serverConfig, &requestHandler);
        if (!server.listen())
            throw Core::Exception(QString("<0499f9b8> Cannot start server on port: %1").arg(port));

        qCInfo(log) << "<a2518af6> Signer listening on port:" << port;

        return app.exec();
    } catch (const std::exception& e) {
        qCCritical(log) << "<e1999c7f> Application terminated with error:" << e.what();
        return 1;
    }
}

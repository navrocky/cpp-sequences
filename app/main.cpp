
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

#include <lib/core/app_reloader.h>
#include <lib/core/command_line_options.h>
#include <lib/core/config.h>
#include <lib/core/config_change_detector.h>
#include <lib/core/env_config_value_provider.h>
#include <lib/core/exception.h>

#include "../config.h"
#include "common/banner.h"
#include "common/config_loader.h"
#include "configuration/app.h"
#include "configuration/logger.h"

using namespace std;
using namespace Core;

namespace {
Q_LOGGING_CATEGORY(log, "Main")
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

CommandLineOptionsPtr getCommandLineOpts(const QCommandLineParser& parser, const QCommandLineOption& optOption)
{
    auto opts = parser.values(optOption);
    auto result = std::make_shared<CommandLineOptions>();
    for (const auto& s : qAsConst(opts)) {
        result->parseAndAdd(s);
    }
    return result;
}

int main(int argc, char* argv[])
{
    qRegisterMetaType<std::vector<QString>>();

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

        QCommandLineOption optOption(QStringList() << "o"
                                                   << "opt",
            QCoreApplication::translate("main", "Specify option value. Example: -o exitAfterStart=true"),
            QCoreApplication::translate("main", "value"));
        parser.addOption(optOption);

        parser.process(app);

        printBanner(QCoreApplication::applicationVersion());

        auto configFile = parser.value(configOption);
        qCDebug(log) << "<0837db99> Load config from" << configFile;
        Options opts("SIGNER_", ConfigNode());

        opts.setCmdLineOpts(getCommandLineOpts(parser, optOption));

        ConfigValueProvidersPtr configValueProviders = std::make_shared<Core::ConfigValueProviders>();
        configValueProviders->add<EnvConfigValueProvider>();

        auto initialConfig = loadConfig(configValueProviders, configFile);
        opts.setConfig(initialConfig);
        auto configReloadingInterval = opts.getOrDefault("configReloadInterval", 5000);
        qCDebug(log) << "<46e44574> Check for config changes every" << configReloadingInterval << "ms";
        Core::ConfigChangeDetector configChangeDetector(
            configReloadingInterval, initialConfig, [&]() { return loadConfig(configValueProviders, configFile); });

        AppReloader appReloader(initialConfig, [&](const ConfigNode& config) {
            opts.setConfig(config);
            return std::make_shared<Configuration::App>(config, loggerConfiguration, opts);
        });
        QObject::connect(&configChangeDetector, &ConfigChangeDetector::changed, &appReloader, &AppReloader::reload);

        bool exitAfterStart = opts.getOrDefault("exitAfterStart", false);

        if (exitAfterStart) {
            qCInfo(log) << "<cbdf794e> Application exited because exitAfterStart flag is enabled";
            return 0;
        }

        int result = app.exec();

        qCInfo(log) << "<421f55d8> Application exited with code:" << result;

        return result;
    } catch (const std::exception& e) {
        qCCritical(log) << "<e1999c7f> Application terminated with error:" << e.what();
        return 1;
    }
}

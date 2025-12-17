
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

#include <lib/config/command_line_config_provider.h>
#include <lib/config/config_node.h>
#include <lib/config/env_config_provider.h>
#include <lib/config/env_config_value_provider.h>
#include <lib/config/qvariant_config_provider.h>
#include <lib/core/exception.h>

#include "../config.h"
#include "common/app_reloader.h"
#include "common/banner.h"
#include "common/config_change_detector.h"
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
    sl << APP_VERSION;
    QString buildVariant = BUILD_VARIANT;
    if (!buildVariant.isEmpty())
        sl << buildVariant;
    return sl.join("-");
}

int main(int argc, char* argv[], char* envp[])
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

        // Инициализируем конфигурацию
        auto configFile = parser.value(configOption);
        qCInfo(log) << "<0837db99> Load config from" << configFile;
        auto initialConfig = loadYamlConfig(configFile);

        auto configValueProviders = std::make_shared<Config::ConfigValueProviders>();
        configValueProviders->add<Config::EnvConfigValueProvider>();

        loggerConfiguration.applyConfig(Config::ConfigNode(makeNNShared<Config::Context>(Config::Context {
            .configProviders = {
                makeNNShared<Config::QVariantConfigProvider>(initialConfig),
            },
            .configValueProviders = configValueProviders,
        })));

        auto envConfigProvider = makeNNShared<Config::EnvConfigProvider>(Config::EnvConfigProvider::Opts {
            .prefix = "SIGNER_",
            .envp = envp,
        });

        auto commandLineConfigProvider = makeNNShared<Config::CommandLineConfigProvider>(parser.values(optOption));

        auto createConfigNode = [&](const QVariant& config) {
            auto configNodeCtx = makeNNShared<Config::Context>(Config::Context {
                .configProviders = {
                    commandLineConfigProvider,
                    envConfigProvider,
                    makeNNShared<Config::QVariantConfigProvider>(config),
                },
                .configValueProviders = configValueProviders,
            });
            return Config::ConfigNode(configNodeCtx);
        };

        auto rootConfig = createConfigNode(initialConfig);

        auto configReloadingInterval = rootConfig["configReloadInterval"].getOrDefault(5000);
        qCDebug(log) << "<46e44574> Check for config changes every" << configReloadingInterval << "ms";
        ConfigChangeDetector configChangeDetector(
            configReloadingInterval, initialConfig, [&]() { return loadYamlConfig(configFile); });

        AppReloader appReloader(initialConfig, [&](const QVariant& config) {
            return std::make_shared<Configuration::App>(config, createConfigNode(config), loggerConfiguration);
        });
        QObject::connect(&configChangeDetector, &ConfigChangeDetector::changed, &appReloader,
            [&appReloader](const QVariant& c) { appReloader.reload(c); });

        bool exitAfterStart = rootConfig["exitAfterStart"].getOrDefault(false);

        if (exitAfterStart) {
            qCInfo(log) << "<cbdf794e> Application exited because exitAfterStart flag is enabled";
            return 0;
        }

        int result = app.exec();

        qCInfo(log) << "<421f55d8> Application exited with code:" << result;

        return result;
    } catch (const std::exception& e) {
        qCCritical(log).noquote() << "<e1999c7f> Application terminated with error:" << Core::exceptionToString(e);
        return 1;
    }
}

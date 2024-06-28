#include "app.h"

#include <QLoggingCategory>

#include <common/request_handler.h>
#include <common/requests_watch_dog.h>
#include <lib/crypto/provider_factory.h>
#include <lib/xml/smev3_signer.h>
#ifdef USE_OPENSSL
#include <lib/crypto/openssl/provider.h>
#endif
#ifdef USE_CRYPTOPRO
#include <lib/crypto/cryptopro/provider.h>
#endif

namespace Configuration {

namespace {
Q_LOGGING_CATEGORY(log, "App")
}

App::App(const Core::ConfigNode& config, Configuration::Logger& loggerConfiguration, Options& opts)
    : shutdownForReload(false)
{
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

    auto providerName = opts.require<QString>("provider");
    auto providerConfig = config[providerName];
    auto provider = providers.build(providerName, providerConfig);
    qCInfo(log) << "<697f3598> Use crypto provider:" << providerName;

    telemetryConf = std::make_shared<Configuration::Telemetry>();

    auto watchDogConfig = config.follow("watchDog");
    auto requestsWatchDog = std::make_shared<RequestsWatchDog>(RequestsWatchDog::Opts {
        .checkIntervalInMsecs = watchDogConfig["checkIntervalInMsecs"].optInt(1000),
        .timeLimitInMsecs = watchDogConfig["timeLimitInMsecs"].optInt(20000),
        .onHung =
            [](const auto& info) {
                qCCritical(log) << "<bd05dc1f> Terminating on hung with exit code 2";
                _exit(2);
            },
    });

    auto requestHandler = std::make_shared<RequestHandler>(RequestHandler::Opts {
        .username = config["username"].reqStr(),
        .password = config["password"].reqStr(),
        .maxRequestsInFlight = config["maxRequestsInFlight"].optInt(100),
        .watchDog = requestsWatchDog,
    });

    auto smev3XmlSigner = std::make_shared<XML::Smev3Signer>(provider);

    healthCheckController = std::make_shared<HealthcheckController>(requestHandler);
    mainPageController = std::make_shared<MainPageController>(requestHandler);
    apiV1Controller = std::make_shared<ApiV1Controller>(provider, requestHandler, smev3XmlSigner);
    apiV2Controller = std::make_shared<ApiV2Controller>(provider, requestHandler, smev3XmlSigner);
#ifdef USE_DEBUG_TOOLS
    debugController = std::make_shared<DebugController>(requestHandler);
#endif
    telemetryConf->configureRequestHandler(requestHandler);

    httpServerConf = std::make_shared<HttpServer>(opts, requestHandler);

    systemSignalHandler = std::make_shared<SystemSignalHandler>(SystemSignalHandler::Term | SystemSignalHandler::Int);

    gracefulShutdown = std::make_shared<GracefulShutdown>(
        httpServerConf->getServer(), requestHandler, opts.getOrDefault("shutdownTimeout", 10000));

    QObject::connect(systemSignalHandler.get(), &SystemSignalHandler::onSignal, gracefulShutdown.get(), [&]() {
        shutdownForReload = false;
        gracefulShutdown->shutdown();
    });

    QObject::connect(gracefulShutdown.get(), &GracefulShutdown::onClose, this, [this]() {
        if (shutdownForReload) {
            emit shutdowned();
        } else {
            qCDebug(log) << "<26bc7616> Close application";
            QCoreApplication::exit();
        }
    });

    QObject::connect(gracefulShutdown.get(), &GracefulShutdown::onCloseByTimeout, this, [this]() {
        if (shutdownForReload) {
            emit shutdowned();
        } else {
            qCWarning(log) << "<d0f22e85> Timeout reached. Terminating with exit code 1";
            _exit(1);
        }
    });

    // static controllers must be latest in initialization sequence
    swaggerController = std::make_shared<SwaggerController>(requestHandler);
    staticController = std::make_shared<StaticController>(requestHandler);

    qCInfo(log) << "<a2518af6> Signer listening on port:" << httpServerConf->getPort();
}

void App::shutdown()
{
    shutdownForReload = true;
    gracefulShutdown->shutdown();
}

}

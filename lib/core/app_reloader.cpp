#include "app_reloader.h"

#include <QCoreApplication>
#include <QLoggingCategory>

namespace Core {

namespace {
Q_LOGGING_CATEGORY(log, "AppReloader")
}

AppReloader::AppReloader(
    const ConfigNode& initialConfig, const std::function<std::shared_ptr<Application>(const ConfigNode&)>& appBuilder)
    : reloading(false)
    , appBuilder(appBuilder)
{
    buildNewApp(initialConfig);
}

void AppReloader::reload(const ConfigNode& config)
{
    if (reloading)
        return;
    reloading = true;
    qCDebug(log) << "<175ee037> Reload application";
    newConfig = config;
    if (currentApp)
        currentApp->shutdown();
    else
        appShutdowned();
}

void AppReloader::buildNewApp(const ConfigNode& config)
{
    currentApp = appBuilder(config);
    connect(currentApp.get(), &Application::shutdowned, this, &AppReloader::appShutdowned);
}

void AppReloader::appShutdowned()
{
    currentApp.reset();
    reloading = false;
    try {
        buildNewApp(newConfig);
    } catch (const std::exception& e) {
        qCCritical(log) << "<6eba3a5a> Error during app reloading:" << e.what();
    }
}

}

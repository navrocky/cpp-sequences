#include "app_reloader.h"

#include <QCoreApplication>
#include <QLoggingCategory>

#include <lib/core/class_logger.h>

CLASS_LOGGER(AppReloader)

AppReloader::AppReloader(const QVariant& initialConfig, const AppBuilder& appBuilder)
    : reloading(false)
    , appBuilder(appBuilder)
{
    buildNewApp(initialConfig);
}

void AppReloader::reload(const QVariant& config)
{
    if (reloading)
        return;
    reloading = true;
    qCDebug(log) << "<6028691c> Reload application";
    newConfig = config;
    if (currentApp)
        currentApp->shutdown();
    else
        appShutdowned();
}

void AppReloader::buildNewApp(const QVariant& config)
{
    currentApp = appBuilder(config);
    connect(currentApp.get(), &ReloadedApplication::shutdowned, this, &AppReloader::appShutdowned);
}

void AppReloader::appShutdowned()
{
    currentApp.reset();
    reloading = false;
    try {
        buildNewApp(newConfig);
    } catch (const std::exception& e) {
        qCCritical(log).noquote() << "<6eba3a5a> Error during app reloading:" << Core::exceptionToString(e);
    }
}

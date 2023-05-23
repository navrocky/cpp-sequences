#pragma once

#include <functional>

#include <QObject>

#include "config.h"

namespace Core {

class Application : public QObject {
    Q_OBJECT
public:
    virtual void shutdown() = 0;
signals:
    void shutdowned();
};

class AppReloader : public QObject {
    Q_OBJECT
public:
    AppReloader(const ConfigNode& initialConfig,
        const std::function<std::shared_ptr<Application>(const ConfigNode&)>& appBuilder);

    void reload(const ConfigNode& config);

private:
    void buildNewApp(const ConfigNode& config);
    void appShutdowned();

    ConfigNode newConfig;
    bool reloading;
    std::function<std::shared_ptr<Application>(const ConfigNode&)> appBuilder;
    std::shared_ptr<Application> currentApp;
};

}

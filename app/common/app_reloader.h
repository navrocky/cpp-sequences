#pragma once

#include <functional>

#include <QObject>

#include <lib/config/config_node.h>

class ReloadedApplication : public QObject {
    Q_OBJECT
public:
    virtual void shutdown() = 0;
signals:
    void shutdowned();
};

class AppReloader : public QObject {
    Q_OBJECT
public:
    using AppBuilder = std::function<std::shared_ptr<ReloadedApplication>(const QVariant&)>;

    AppReloader(const QVariant& initialConfig, const AppBuilder& appBuilder);

    void reload(const QVariant& config);

private:
    void buildNewApp(const QVariant& config);
    void appShutdowned();

    QVariant newConfig;
    bool reloading;
    AppBuilder appBuilder;
    std::shared_ptr<ReloadedApplication> currentApp;
};

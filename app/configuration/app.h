#pragma once

#include <common/graceful_shutdown.h>
#include <common/system_signal_handler.h>
#include <http/controller.h>
#include <http/server.h>

#include "common/app_reloader.h"
#include "logger.h"
#include "telemetry.h"

namespace Configuration {

class App : public ReloadedApplication {
    Q_OBJECT
public:
    App(const QVariant& rawConfig, const Config::ConfigNode& config, Logger& loggerConfiguration);

    void shutdown() override;

private:
    template <typename T>
    using Ptr = std::shared_ptr<T>;

    bool shutdownForReload;
    Ptr<Telemetry> telemetryConf;
    Ptr<HTTP::Server> httpServer;
    Ptr<SystemSignalHandler> systemSignalHandler;
    Ptr<GracefulShutdown> gracefulShutdown;

    std::vector<Ptr<HTTP::Controller>> controllers;
};

}

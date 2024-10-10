#pragma once

#include <common/graceful_shutdown.h>
#include <common/system_signal_handler.h>
#include <http/controller.h>
#include <http/server.h>
#include <lib/core/app_reloader.h>
#include <lib/core/config.h>

#include "logger.h"
#include "telemetry.h"

namespace Configuration {

class App : public Core::Application {
    Q_OBJECT
public:
    App(const Core::ConfigNode& config, Logger& loggerConfiguration, Core::Options& opts);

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

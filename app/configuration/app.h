#pragma once

#include <common/graceful_shutdown.h>
#include <common/system_signal_handler.h>
#include <controllers/api_v1_controller.h>
#include <controllers/api_v2_controller.h>
#include <controllers/api_v3/key_containers_controller.h>
#include <controllers/healthcheck_controller.h>
#include <controllers/main_page_controller.h>
#include <controllers/static_controller.h>
#include <controllers/swagger_controller.h>
#include <controllers/cp_dss/certs_controller.h>
#ifdef USE_DEBUG_TOOLS
#include <controllers/debug_controller.h>
#endif
#include <lib/core/app_reloader.h>
#include <lib/core/config.h>
#include <http/server.h>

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
    Ptr<HealthcheckController> healthCheckController;
    Ptr<MainPageController> mainPageController;
    Ptr<ApiV1Controller> apiV1Controller;
    Ptr<ApiV2Controller> apiV2Controller;
    Ptr<ApiV3::KeyContainersController> apiV3KeyContainerController;
    Ptr<CpDss::CertsController> cpDssCertsController;
#ifdef USE_DEBUG_TOOLS
    Ptr<DebugController> debugController;
#endif
    Ptr<SwaggerController> swaggerController;
    Ptr<StaticController> staticController;
    Ptr<SystemSignalHandler> systemSignalHandler;
    Ptr<GracefulShutdown> gracefulShutdown;
};

}

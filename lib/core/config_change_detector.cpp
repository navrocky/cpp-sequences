#include "config_change_detector.h"

#include <QLoggingCategory>
#include <QTimer>

namespace Core {

namespace {
Q_LOGGING_CATEGORY(log, "ConfigChangeDetector")
}

ConfigChangeDetector::ConfigChangeDetector(
    int intervalMs, const ConfigNode& initialConfig, const std::function<ConfigNode()>& configLoader)
    : configLoader(configLoader)
    , prevConfig(initialConfig)
{
    auto timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &ConfigChangeDetector::detect);
    timer->setInterval(intervalMs);
    timer->start();
}

void ConfigChangeDetector::detect()
{
    ConfigNode newConfig;
    try {
        newConfig = configLoader();
    } catch (const std::exception& e) {
        qCCritical(log) << "<a889cf0f> Config loading error:" << e.what();
        return;
    }
    if (newConfig == prevConfig)
        return;
    prevConfig = newConfig;
    emit changed(newConfig);
}

}

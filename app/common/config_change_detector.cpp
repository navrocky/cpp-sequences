#include "config_change_detector.h"

#include <QLoggingCategory>
#include <QTimer>

#include <lib/core/class_logger.h>

CLASS_LOGGER(ConfigChangeDetector)

ConfigChangeDetector::ConfigChangeDetector(
    int intervalMs, const QVariant& initialConfig, const ConfigLoader& configLoader)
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
    QVariant newConfig;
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

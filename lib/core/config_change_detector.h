#pragma once

#include <QObject>

#include <functional>

#include "config.h"

namespace Core {

class ConfigChangeDetector : public QObject {
    Q_OBJECT
public:
    ConfigChangeDetector(
        int intervalMs, const ConfigNode& initialConfig, const std::function<ConfigNode()>& configLoader);

signals:
    void changed(const ConfigNode& config);

private:
    void detect();

    std::function<ConfigNode()> configLoader;
    ConfigNode prevConfig;
};

}

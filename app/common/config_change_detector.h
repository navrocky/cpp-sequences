#pragma once

#include <QObject>
#include <QVariant>

#include <functional>

class ConfigChangeDetector : public QObject {
    Q_OBJECT
public:
    using ConfigLoader = std::function<QVariant()>;

    ConfigChangeDetector(int intervalMs, const QVariant& initialConfig, const ConfigLoader& configLoader);

signals:
    void changed(const QVariant& config);

private:
    void detect();

    ConfigLoader configLoader;
    QVariant prevConfig;
};

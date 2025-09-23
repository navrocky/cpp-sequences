#pragma once

#include <QString>

namespace Telemetry {
namespace Metrics {

class BaseMetric {
public:
    BaseMetric(const QString& name, const QString& description);
    virtual ~BaseMetric();
    QString getName() const;
    QString getDescription() const;

private:
    QString name;
    QString description;
};

}
}

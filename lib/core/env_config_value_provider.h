#pragma once

#include "config.h"

namespace Core {

class EnvConfigValueProvider : public ConfigValueProvider {
public:
    QString name() const override;
    QVariant getValue(const QString& varName) const override;
};

}

#pragma once

#include "config_value_provider.h"

namespace Config {

/// Получение значений для подстановки из переменных среды
class EnvConfigValueProvider : public ConfigValueProvider {
public:
    QString name() const override;
    QVariant getValue(const QString& varName) const override;
};

}

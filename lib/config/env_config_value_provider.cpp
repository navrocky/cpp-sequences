#include "env_config_value_provider.h"

namespace Config {

QString EnvConfigValueProvider::name() const { return "env"; }

QVariant EnvConfigValueProvider::getValue(const QString& varName) const
{
    auto val = std::getenv(varName.toStdString().data());
    if (!val)
        return QVariant();
    return QString::fromLocal8Bit(val);
}

}

#include "options.h"

#include <QRegularExpression>

#include <lib/core/exception.h>

QString camelCaseToSnakeCase(const QString& prefix, QString s)
{
    static const auto rx = QRegularExpression("(?<=[a-z0-9])(?=[A-Z])");
    s.replace(rx, "_");
    return (prefix + s).toUpper();
}

Options::Options(const QString& envPrefix, const Core::Config& config)
    : envPrefix(envPrefix)
    , config(config)
{
}

bool Options::getVariant(const QString& name, QVariant& outValue) const
{
    auto envName = camelCaseToSnakeCase(envPrefix, name).toLocal8Bit();
    auto envVal = std::getenv(envName.data());
    if (envVal) {
        outValue = QString::fromLocal8Bit(envVal);
        return true;
    }

    auto v = config[name];
    if (!v.isNull()) {
        outValue = v;
        return true;
    }

    return false;
}

#include "options.h"

#include <QRegularExpression>

#include "command_line_options.h"

namespace Core {

QString camelCaseToSnakeCase(const QString& prefix, QString s)
{
    static const auto rx = QRegularExpression("(?<=[a-z0-9])(?=[A-Z])");
    s.replace(rx, "_");
    s.replace(".", "_");
    return (prefix + s).toUpper();
}

QString joinPaths(const QString& p1, const QString& p2)
{
    QString result = p1;
    if (!result.isEmpty())
        result += ".";
    result += p2;
    return result;
}

Options::Options(const QString& envPrefix, const ConfigNode& config, const QString& path)
    : envPrefix(envPrefix)
    , config(config)
    , path(path)
{
}

Options Options::getGroup(const QString& path) const { return Options(envPrefix, config, joinPaths(this->path, path)); }

void Options::setConfig(const ConfigNode& config) { this->config = config; }

void Options::setCmdLineOpts(const CommandLineOptionsPtr& v) { cmdLineOpts = v; }

QString Options::getFullPath(const QString& path) const { return joinPaths(this->path, path); }

bool Options::getVariant(const QString& path, QVariant& outValue) const
{
    auto fullPath = getFullPath(path);

    if (cmdLineOpts) {
        auto v = cmdLineOpts->tryGet(fullPath);
        if (v) {
            outValue = *v;
            return true;
        }
    }

    auto envName = camelCaseToSnakeCase(envPrefix, fullPath).toLocal8Bit();
    auto envVal = std::getenv(envName.data());
    if (envVal) {
        outValue = QString::fromLocal8Bit(envVal);
        return true;
    }

    auto v = config.follow(fullPath).getValue();
    if (!v.isNull()) {
        outValue = v;
        return true;
    }

    return false;
}

}

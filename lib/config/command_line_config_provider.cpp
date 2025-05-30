#include "command_line_config_provider.h"

#include <QRegularExpression>

#include <lib/core/exception.h>
#include <lib/core/logger.h>

#include "tools.h"

CLASS_LOGGER(Config::CommandLineConfigProvider)

namespace Config {
namespace {
Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, rx, ("^([^=]+)=(.*)$"))
Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, listItemRx, ("^\\.([0-9]+)\\..+"));
}

CommandLineConfigProvider::CommandLineConfigProvider(const QStringList& opts)
{
    for (const auto& opt : opts) {
        parseAndAdd(opt);
    }
    if (log().isDebugEnabled()) {
        Core::LoggerVars vars;
        for (const auto& kv : keyValues) {
            vars.push_back({ kv.first, kv.second });
        }
        Core::logInit(log, "<f8edf79c>", vars);
    }
}

std::optional<QString> CommandLineConfigProvider::getValue(const Path& path)
{
    auto it = keyValues.find(path.toString());
    return it != keyValues.end() ? std::optional(it->second) : std::nullopt;
}

ConfigProvider::NodeType CommandLineConfigProvider::getNodeType(const Path& path)
{
    return Tools::getNodeType(path.toString(), keyValues, *listItemRx);
}

std::optional<ConfigProvider::ListInfo> CommandLineConfigProvider::getListInfo(const Path& path)
{
    return Tools::getListInfo(path.toString(), keyValues, *listItemRx);
}

void CommandLineConfigProvider::parseAndAdd(const QString& s)
{
    auto m = rx->match(s);
    if (!m.hasMatch())
        throw Core::IllegalArgumentException(
            QString("<c4a915db> Option \"%1\" does not match pattern \"key=value\"").arg(s));
    auto key = m.captured(1).trimmed();
    auto value = m.captured(2);
    keyValues[key] = value;
}
}

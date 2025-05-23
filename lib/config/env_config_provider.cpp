#include "env_config_provider.h"

#include <QRegularExpression>

#include <lib/core/exception.h>
#include <lib/core/logger.h>

#include "tools.h"

CLASS_LOGGER(Config::EnvConfigProvider)

namespace Config {
namespace {

Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, listItemRx, ("^_([0-9]+)_.+"));
Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, camelCaseRx, ("(?<=[a-z0-9])(?=[A-Z])"));

QString camelCaseToSnakeCase(QString s)
{
    s.replace(*camelCaseRx, "_");
    s.replace(".", "_");
    return s.toUpper();
}

struct KeyValue {
    std::string key;
    std::string value;
};

KeyValue parseKeyValue(const std::string& s)
{
    auto i = s.find("=");
    if (i == std::string::npos)
        return { .key = s };
    return {
        .key = s.substr(0, i),
        .value = s.substr(i + 1),
    };
}

}

EnvConfigProvider::EnvConfigProvider(Opts&& opts)
    : opts(std::move(opts))
{
    envs = getAllEnvs(this->opts);

    if (log().isDebugEnabled()) {
        Core::LoggerVars vars;
        vars.push_back(LOG_VAR(this->opts.prefix));
        for (const auto& kv : envs) {
            vars.push_back({ kv.first, kv.second });
        }
        Core::logInit(log, "<670f62f5>", vars);
    }
}

EnvConfigProvider::Envs EnvConfigProvider::getAllEnvs(const Opts& opts)
{
    Envs m;
    for (char** env = opts.envp; *env != 0; env++) {
        auto kv = parseKeyValue(*env);
        auto key = QString::fromStdString(kv.key);
        if (!key.startsWith(opts.prefix))
            continue;
        key = key.right(key.size() - opts.prefix.size());
        m[key] = QString::fromStdString(kv.value);
    }
    return m;
}

std::optional<QString> EnvConfigProvider::getValue(const Path& path)
{
    auto envName = camelCaseToSnakeCase(path.toString()).toLocal8Bit();
    auto it = envs.find(envName);
    return it != envs.end() ? std::optional(it->second) : std::nullopt;
}

ConfigProvider::NodeType EnvConfigProvider::getNodeType(const Path& path)
{
    return Tools::getNodeType(camelCaseToSnakeCase(path.toString()), envs, *listItemRx);
}

std::optional<ConfigProvider::ListInfo> EnvConfigProvider::getListInfo(const Path& path)
{
    return Tools::getListInfo(camelCaseToSnakeCase(path.toString()), envs, *listItemRx);
}

}

#pragma once

#include "config_provider.h"

namespace Config {

/// Получение конфигурации из переменных среды
class EnvConfigProvider : public ConfigProvider {
public:
    struct Opts {
        QString prefix;

        /// Список всех переменных среды
        char** envp;
    };

    EnvConfigProvider(Opts&& opts);

    std::optional<QString> getValue(const Path& path) override;
    std::optional<ListInfo> getListInfo(const Path& path) override;
    NodeType getNodeType(const Path& path) override;

private:
    using Envs = std::map<QString, QString>;

    static Envs getAllEnvs(const Opts& opts);

    Opts opts;
    Envs envs;
};
}

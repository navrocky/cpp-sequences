#pragma once

#include <map>

#include <QString>

#include "config_provider.h"

namespace Config {

/// Получение конфигурации из опций командной строки
class CommandLineConfigProvider : public ConfigProvider {
public:
    CommandLineConfigProvider(const QStringList& opts);
    std::optional<QString> getValue(const Path& path) override;
    std::optional<ListInfo> getListInfo(const Path& path) override;
    NodeType getNodeType(const Path& path) override;

private:
    void parseAndAdd(const QString& s);
    std::map<QString, QString> keyValues;
};
}

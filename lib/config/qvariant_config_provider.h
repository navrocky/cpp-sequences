#pragma once

#include "config_provider.h"

namespace Config {

/// Получение конфигурации из древовидной структуры QVariant
class QVariantConfigProvider : public ConfigProvider {
public:
    QVariantConfigProvider(const QVariant& root);

    std::optional<QString> getValue(const Path& path) override;
    std::optional<ListInfo> getListInfo(const Path& path) override;
    NodeType getNodeType(const Path& path) override;

private:
    QVariant root;
};
}

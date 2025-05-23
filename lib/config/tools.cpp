#include "tools.h"

namespace Config {
namespace Tools {

ConfigProvider::NodeType getNodeType(
    const QString& varName, const KeyValues& keyValues, const QRegularExpression& listItemRx)
{
    int exactKeysCount = 0;
    int subKeysCount = 0;
    int maxItemIndex = -1;
    for (const auto& v : keyValues) {
        if (!v.first.startsWith(varName))
            continue;
        auto keyNameRest = v.first.right(v.first.size() - varName.size());
        if (auto m = listItemRx.match(keyNameRest); m.hasMatch()) {
            auto index = m.captured(1).toInt();
            maxItemIndex = std::max(maxItemIndex, index);
            continue;
        }
        if (v.first == varName)
            exactKeysCount++;
        else
            subKeysCount++;
    }

    if (maxItemIndex >= 0)
        return ConfigProvider::NodeType::List;
    if (subKeysCount > 0)
        return ConfigProvider::NodeType::Map;
    if (exactKeysCount > 0)
        return ConfigProvider::NodeType::Value;

    return ConfigProvider::NodeType::Null;
}

std::optional<ConfigProvider::ListInfo> getListInfo(
    const QString& varName, const KeyValues& keyValues, const QRegularExpression& listItemRx)
{
    int maxItemIndex = -1;
    for (const auto& v : keyValues) {
        if (!v.first.startsWith(varName))
            continue;
        auto keyNameRest = v.first.right(v.first.size() - varName.size());
        if (auto m = listItemRx.match(keyNameRest); m.hasMatch()) {
            auto index = m.captured(1).toInt();
            maxItemIndex = std::max(maxItemIndex, index);
            continue;
        }
    }
    if (maxItemIndex >= 0)
        return ConfigProvider::ListInfo { .itemsCount = maxItemIndex + 1 };
    else
        return std::nullopt;
}

}
}

#pragma once

#include <QVariant>

#include "path.h"

namespace Config {

/// Поставщик данных конфигурации
class ConfigProvider {
public:
    enum class NodeType {
        Null,
        Value,
        List,
        Map,
    };

    struct ListInfo {
        int itemsCount;
    };

    virtual ~ConfigProvider() { }

    /// Получение текущего значения по пути, если это одиночное значение, не список и не объект. Иначе вернет пустоту
    virtual std::optional<QString> getValue(const Path& path) = 0;

    /// Получение информации о списке, если по пути находится список, иначе вернет пустоту
    virtual std::optional<ListInfo> getListInfo(const Path& path) = 0;

    /// Получение типа элемента
    virtual NodeType getNodeType(const Path& path) = 0;
};

}

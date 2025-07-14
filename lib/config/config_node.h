#pragma once

#include <QString>
#include <QStringList>
#include <QVariant>

#include <lib/core/exception.h>

#include "config_node_exception.h"
#include "definitions.h"
#include "path.h"

namespace Config {

struct Context {
    std::vector<ConfigProviderNNPtr> configProviders;
    ConfigValueProvidersPtr configValueProviders;
};

template <typename T>
T strToValue(const QString&);

template <typename T>
QString getTypeName();

class ConfigNode {
public:
    ConfigNode();
    ConfigNode(const ConfigNode& other);
    ConfigNode(const ContextNNConstPtr& ctx);
    ConfigNode(const ContextNNConstPtr& ctx, Path&& fullPath);

    bool isNull() const;

    template <typename T>
    T getOrDefault(const T& defaultValue = T()) const
    {
        const auto& v = getValue();
        try {
            return v ? strToValue<T>(*v) : defaultValue;
        } catch (const std::exception&) {
            std::throw_with_nested(ConfigNodeException(Core::StdError::IllegalArgument,
                QString("<fbfb56c3> Config value format error. value=\"%1\", expectedType=%2")
                    .arg(*v, getTypeName<T>()),
                fullPath));
        }
    }

    template <typename T>
    std::optional<T> getOptional() const
    {
        const auto& v = getValue();
        return v ? std::optional(strToValue<T>(*v)) : std::nullopt;
    }

    template <typename T>
    T getRequired() const
    {
        return strToValue<T>(requireValue());
    }

    /// Пройти по пути
    ConfigNode follow(const QString& path) const;
    ConfigNode follow(const Path& path) const;
    inline ConfigNode operator[](const QString& path) const { return follow(path); };

    const Path& getPath() const { return fullPath; }

    /// Получить список
    QList<ConfigNode> optList() const;
    QList<ConfigNode> reqList() const;

private:
    std::optional<QList<ConfigNode>> getList() const;
    std::optional<QString> getValue() const;
    QString requireValue() const;

    ContextConstPtr ctx;
    Path fullPath;
};

}

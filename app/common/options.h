#pragma once

#include <lib/core/config.h>
#include <lib/core/exception.h>

class Options {
public:
    Options(const QString& envPrefix, const Core::ConfigNode& config, const QString& path = "");

    Options getGroup(const QString& path) const;

    void setConfig(const Core::ConfigNode& config);

    template <typename T>
    bool get(const QString& path, T& outValue) const
    {
        QVariant var;
        if (!getVariant(path, var))
            return false;

        auto v = var.value<T>();
        if (v == T())
            return false;

        outValue = v;
        return true;
    }

    template <typename T>
    T require(const QString& path) const
    {
        T v;
        if (get(path, v))
            return v;
        else
            throw Core::Exception(
                Core::StdError::ArgumentRequired, QString("<7feaabb9> Option required: %1").arg(getFullPath(path)));
    }

    template <typename T>
    T getOrDefault(const QString& path, const T& defaultValue) const
    {
        T v;
        if (get(path, v))
            return v;
        else
            return defaultValue;
    }

protected:
    QString getFullPath(const QString& path) const;
    bool getVariant(const QString& path, QVariant& outValue) const;

private:
    QString envPrefix;
    Core::ConfigNode config;
    QString path;
};

#pragma once

#include <lib/core/config.h>
#include <lib/core/exception.h>

class Options {
public:
    Options(const QString& envPrefix, const Core::Config& config);

    template <typename T> bool get(const QString& name, T& outValue) const
    {
        QVariant var;
        if (!getVariant(name, var))
            return false;

        auto v = var.value<T>();
        if (v == T())
            return false;

        outValue = v;
        return true;
    }

    template <typename T> T require(const QString& name) const
    {
        T v;
        if (get(name, v))
            return v;
        else
            throw Core::Exception(QString("<7feaabb9> Option required: %1").arg(name));
    }

    template <typename T> T getOrDefault(const QString& name, const T& defaultValue) const
    {
        T v;
        if (get(name, v))
            return v;
        else
            return defaultValue;
    }

private:
    bool getVariant(const QString& name, QVariant& outValue) const;

    QString envPrefix;
    const Core::Config& config;
};

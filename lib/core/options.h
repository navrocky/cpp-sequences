#pragma once

#include "config.h"
#include "definitions.h"
#include "exception.h"

namespace Core {

class Options {
public:
    Options(const QString& envPrefix, const ConfigNode& config = ConfigNode(), const QString& path = "");

    Options getGroup(const QString& path) const;

    void setConfig(const ConfigNode& config);
    void setCmdLineOpts(const CommandLineOptionsPtr& v);

    template <typename T>
    bool get(const QString& path, T& outValue) const
    {
        QVariant var;
        if (!getVariant(path, var))
            return false;

        auto v = var.value<T>();
        // if (v == T())
        //     return false;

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
            throw Exception(
                StdError::ArgumentRequired, QString("<7feaabb9> Option required: %1").arg(getFullPath(path)));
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
    ConfigNode config;
    QString path;
    CommandLineOptionsPtr cmdLineOpts;
};

}

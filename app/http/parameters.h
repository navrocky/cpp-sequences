#pragma once

#include <QVariant>

#include <lib/3rdparty/http-server/const.h>
#include <lib/core/exception.h>
#include <lib/core/variant_tools.h>

namespace HTTP {

class BaseParameter {
public:
    BaseParameter(const HttpDataPtr& data, const QString& name);

protected:
    QVariant getValue(const HttpDataPtr& data, const QString& name);
    QString getPathValue(const HttpDataPtr& data, const QString& name);
    QString getParamValue(const HttpDataPtr& data, const QString& name);
    QString getFormFieldValue(const HttpDataPtr& data, const QString& name);
    QByteArray getFormFileValue(const HttpDataPtr& data, const QString& name);

    QString name;
    QVariant value;
};

class OptionalParameter : public BaseParameter {
public:
    OptionalParameter(const HttpDataPtr& data, const QString& name);
    template <typename T>
    std::optional<T> as()
    {
        if (value.isNull())
            return std::nullopt;
        try {
            return Core::variantAs<T>(value);
        } catch (const Core::IllegalArgumentException& e) {
            throw Core::IllegalArgumentException(QString("%1, name=%3").arg(e.what(), name));
        }
    }
    template <typename T>
    T as(const T& defaultValue)
    {
        if (value.isNull())
            return defaultValue;
        try {
            return Core::variantAs<T>(value);
        } catch (const Core::IllegalArgumentException& e) {
            throw Core::IllegalArgumentException(QString("%1, name=%3").arg(e.what(), name));
        }
    }
    std::optional<QString> asString();
    QString asString(const QString& defaultValue);
    std::optional<int> asInt();
    int asInt(int defaultValue);
    std::optional<QByteArray> asByteArray();
};

class RequiredParameter : public BaseParameter {
public:
    RequiredParameter(const HttpDataPtr& data, const QString& name);
    template <typename T>
    T as()
    {
        try {
            return Core::variantAs<T>(value);
        } catch (const Core::IllegalArgumentException& e) {
            throw Core::IllegalArgumentException(QString("%1, name=%3").arg(e.what(), name));
        }
    }
    QString asString() { return as<QString>(); }
    int asInt() { return as<int>(); }
    QByteArray asByteArray() { return as<QByteArray>(); }
};

}

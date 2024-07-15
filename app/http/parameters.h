#pragma once

#include <QVariant>

#include <lib/3rdparty/http-server/const.h>
#include <lib/core/exception.h>

namespace HTTP {

template <typename T>
T variantAs(const QVariant&)
{
    static_assert(false, "Not implemented");
}

template <>
QString variantAs<QString>(const QVariant&);

template <>
int variantAs<int>(const QVariant&);

template <>
QByteArray variantAs<QByteArray>(const QVariant&);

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
    T as(const T& defaultValue = T())
    {
        if (value.isNull())
            return defaultValue;
        try {
            return variantAs<T>(value);
        } catch (const Core::IllegalArgumentException& e) {
            throw Core::IllegalArgumentException(QString("%1, name=%3").arg(e.what(), name));
        }
    }
    QString asString(const QString& defaultValue = QString()) { return as<QString>(defaultValue); }
    int asInt(int defaultValue = 0) { return as<int>(defaultValue); }
    QByteArray asByteArray() { return as<QByteArray>(); }
};

class RequiredParameter : public BaseParameter {
public:
    RequiredParameter(const HttpDataPtr& data, const QString& name);
    template <typename T>
    T as()
    {
        try {
            return variantAs<T>(value);
        } catch (const Core::IllegalArgumentException& e) {
            throw Core::IllegalArgumentException(QString("%1, name=%3").arg(e.what(), name));
        }
    }
    QString asString() { return as<QString>(); }
    int asInt() { return as<int>(); }
    QByteArray asByteArray() { return as<QByteArray>(); }
};

}

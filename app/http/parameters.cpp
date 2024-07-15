#include "parameters.h"

#include <lib/3rdparty/http-server/httpRequest.h>

namespace HTTP {

BaseParameter::BaseParameter(const HttpDataPtr& data, const QString& name)
    : name(name)
    , value(getValue(data, name))
{
}

QVariant BaseParameter::getValue(const HttpDataPtr& data, const QString& name)
{
    auto pathValue = getPathValue(data, name);
    if (!pathValue.isEmpty())
        return pathValue;
    auto param = getParamValue(data, name);
    if (!param.isEmpty())
        return param;
    auto formField = getFormFieldValue(data, name);
    if (!formField.isEmpty())
        return formField;
    auto formFile = getFormFileValue(data, name);
    if (!formFile.isEmpty())
        return formFile;
    return QVariant();
}

QString BaseParameter::getPathValue(const HttpDataPtr& data, const QString& name)
{
    auto match = data->state["match"].value<QRegularExpressionMatch>();
    auto value = match.captured(name);
    return value;
}

QString BaseParameter::getParamValue(const HttpDataPtr& data, const QString& name)
{
    return data->request->parameter(name);
}

QString BaseParameter::getFormFieldValue(const HttpDataPtr& data, const QString& name)
{
    auto v = data->request->formField(name);
    if (!v.isEmpty()) {
        if (v[v.length() - 1] == '\r')
            v = v.chopped(1);
        if (!v.isEmpty())
            return v;
    }
    return QString();
}

QByteArray BaseParameter::getFormFileValue(const HttpDataPtr& data, const QString& name)
{
    auto f = data->request->formFile(name);
    return f.file ? f.file->readAll() : QByteArray();
}

OptionalParameter::OptionalParameter(const HttpDataPtr& data, const QString& name)
    : BaseParameter(data, name)
{
}

RequiredParameter::RequiredParameter(const HttpDataPtr& data, const QString& name)
    : BaseParameter(data, name)
{
    if (value.isNull() || (value.type() == QVariant::String && value.toString().isEmpty()))
        throw Core::Exception(
            Core::StdError::ArgumentRequired, QObject::tr("<4939e784> Parameter required: %1").arg(name));
}

template <>
QString variantAs<QString>(const QVariant& v)
{
    if (v.type() != QVariant::String)
        throw Core::IllegalArgumentException(QObject::tr("<a40ae28e> String expected"));
    return v.toString();
}

template <>
int variantAs<int>(const QVariant& v)
{
    switch (v.type()) {
        case QVariant::String: {
            bool ok;
            int res = v.toString().toInt(&ok);
            if (!ok)
                throw Core::IllegalArgumentException(QObject::tr("<e1f34697> Integer expected"));
            return res;
        }
        case QVariant::Int: {
            bool ok;
            int res = v.toInt(&ok);
            if (!ok)
                throw Core::IllegalArgumentException(QObject::tr("<02330041> Integer expected"));
            return res;
        }
        default:
            throw Core::IllegalArgumentException(QObject::tr("<b5dce82b> Integer expected"));
    }
}

template <>
QByteArray variantAs<QByteArray>(const QVariant& v)
{
    switch (v.type()) {
        case QVariant::ByteArray:
            return v.toByteArray();
        case QVariant::String:
            return v.toString().toUtf8();
        default:
            throw Core::IllegalArgumentException(QObject::tr("<fdd63707> Byte array expected"));
    }
}

}

#include "variant_tools.h"

#include "exception.h"

namespace Core {

template <>
QString variantAs<QString>(const QVariant& v)
{
    if (v.type() != QVariant::String)
        throw Core::IllegalArgumentException(QObject::tr("<a40ae28e> String expected"));
    return v.toString();
}

template <>
std::string variantAs<std::string>(const QVariant& v)
{
    return variantAs<QString>(v).toStdString();
}

template <>
bool variantAs<bool>(const QVariant& v)
{
    if (v.type() != QVariant::Bool)
        throw Core::IllegalArgumentException(QObject::tr("<c961c6c0> Boolean value expected"));
    return v.toBool();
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
        case QVariant::LongLong: {
            bool ok;
            int res = v.toInt(&ok);
            if (!ok)
                throw Core::IllegalArgumentException(QObject::tr("<c02b25b8> Integer expected"));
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

template <>
QList<QVariant> variantAs<QList<QVariant>>(const QVariant& v)
{
    if (v.type() != QVariant::List)
        throw Core::IllegalArgumentException(QObject::tr("<37b593dd> List expected"));
    return v.toList();
}

}

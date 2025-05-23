#include "qstring_tools.h"

#include <lib/core/exception.h>

QString operator>>(const QVariant& v, const ToQStringMarker& m)
{
    switch (v.type()) {
        case QVariant::Type::String:
            return v.toString();
        case QVariant::Type::Bool:
            return v.toBool() ? "true" : "false";
        case QVariant::Type::Int:
            return QString::number(v.toInt());
        case QVariant::Type::UInt:
            return QString::number(v.toUInt());
        case QVariant::Type::LongLong:
            return QString::number(v.toLongLong());
        case QVariant::Type::ULongLong:
            return QString::number(v.toULongLong());
        case QVariant::Type::Map:
            return v.toMap() >> toQString();
        default:
            throw Core::InternalErrorException(
                QString("<a85c6b95> Unsupported variant type: %1(%2)").arg(v.typeToName(v.type())).arg(v.type()));
    }
}

bool operator>>(const QString& v, const ToBoolMarker&)
{
    auto s = v.toLower().trimmed();
    if (s == "true" || s == "yes" || s == "on" || s == "1")
        return true;
    else if (s == "false" || s == "no" || s == "off" || s == "0")
        return false;
    else
        throw Core::IllegalArgumentException(QString("<a865714a> Invalid boolean value: %1").arg(s));
}

bool operator>>(const QString& s, const ToIntMarker&)
{
    bool ok;
    int res = s.toInt(&ok);
    if (!ok)
        throw Core::IllegalArgumentException(QObject::tr("<e1f34697> Integer expected"));
    return res;
}

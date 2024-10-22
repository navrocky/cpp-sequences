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
        case QVariant::Type::Map:
            return v.toMap() >> toQString();
        default:
            throw Core::InternalErrorException(QString("<a85c6b95> Unsupported variant type: %1").arg(v.type()));
    }
}

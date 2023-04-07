#include "config.h"

#include "exception.h"

namespace Core {

QString requireString(const Config& conf, const QString& name)
{
    auto value = optionalString(conf, name);
    if (value.isEmpty())
        throw Core::Exception(Core::StdError::ArgumentRequired, QString("<75265a35> Require string: %1").arg(name));
    return value;
}

QString optionalString(const Config& conf, const QString& name)
{
    auto value = conf[name];
    if (value.isNull())
        return QString();
    if (value.type() != QVariant::String)
        throw Core::Exception(
            Core::StdError::IllegalArgument, QString("<a2d214af> Expected string value for name: %1").arg(name));
    return value.toString();
}

}

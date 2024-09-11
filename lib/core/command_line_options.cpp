#include "command_line_options.h"

#include <QRegularExpression>

#include "exception.h"

namespace Core {

Q_GLOBAL_STATIC_WITH_ARGS(QRegularExpression, rx, ("^([^=]+)=(.*)$"))

void CommandLineOptions::parseAndAdd(const QString& s)
{
    auto m = rx->match(s);
    if (!m.hasMatch())
        throw Core::IllegalArgumentException(
            QString("<c4a915db> Option \"%1\" does not match pattern \"key=value\"").arg(s));
    auto key = m.captured(1).trimmed();
    auto value = m.captured(2);
    keyValues[key] = value;
}

std::optional<QString> CommandLineOptions::tryGet(const QString& key) const
{
    auto it = keyValues.find(key);
    return it != keyValues.end() ? std::optional(it->second) : std::nullopt;
}

}

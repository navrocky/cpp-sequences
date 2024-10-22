#pragma once

#include <vector>

#include <QLoggingCategory>
#include <QString>
#include <QVariant>

#include "variant_tools.h"
#include "class_logger.h"

#define LOG_VAR(name) { Core::cleanVarName(#name), name >> Core::toQVariant() }

namespace Core {

QString cleanVarName(const QString& fullVarName);

using Logger = const QLoggingCategory& (*)();

void logInit(const Logger& logger, QString uid, const std::vector<std::pair<QString, QVariant>>& vars);

struct LoggedVars {
    const std::vector<std::pair<QString, QVariant>>& vars;
};
inline LoggedVars logVars(const std::vector<std::pair<QString, QVariant>>& vars) { return { vars }; }
QDebug operator<<(QDebug d, const LoggedVars& vars);

struct LoggedObject {
    const QString& name;
    const std::vector<std::pair<QString, QVariant>>& vars;
};

inline LoggedObject logObject(const QString& name, const std::vector<std::pair<QString, QVariant>>& vars)
{
    return { name, vars };
}
QDebug operator<<(QDebug d, const LoggedObject& vars);

}

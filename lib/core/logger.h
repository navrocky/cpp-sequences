#pragma once

#include <vector>

#include <QLoggingCategory>
#include <QString>
#include <QVariant>

#include "class_logger.h"
#include "variant_tools.h"

#define LOG_VAR(name) { Core::cleanVarName(#name), name >> Core::toQVariant() }

namespace Core {

QString cleanVarName(const QString& fullVarName);

using Logger = const QLoggingCategory& (*)();

using LoggerVar = std::pair<QString, QVariant>;
using LoggerVars = std::vector<LoggerVar>;

void logInit(const Logger& logger, QString uid, const LoggerVars& vars);

struct LoggedVars {
    const std::vector<std::pair<QString, QVariant>>& vars;
};
inline LoggedVars logVars(const LoggerVars& vars) { return { vars }; }
QDebug operator<<(QDebug d, const LoggedVars& vars);

struct LoggedObject {
    const QString& name;
    const std::vector<std::pair<QString, QVariant>>& vars;
};

inline LoggedObject logObject(const QString& name, const LoggerVars& vars) { return { name, vars }; }
QDebug operator<<(QDebug d, const LoggedObject& vars);

}

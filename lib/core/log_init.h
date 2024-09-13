#pragma once

#include <vector>

#include <QLoggingCategory>
#include <QString>
#include <QVariant>

#define LOG_VAR(name) { #name, name }

namespace Core {

using Logger = const QLoggingCategory& (*)();

void logInit(const Logger& logger, QString uid, const std::vector<std::pair<QString, QVariant>>& vars);

}

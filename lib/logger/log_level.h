#pragma once

#include <QtGlobal>

namespace Log {

QtMsgType logLevelFromString(const QString& value);

bool isLevelEnabled(QtMsgType level, QtMsgType currentLogLevel);

}

#include "log_level.h"

#include <lib/core/exception.h>

namespace Log {

QtMsgType logLevelFromString(const QString& value)
{
    auto s = value.toLower();
    if (s == "debug")
        return QtDebugMsg;
    if (s == "info")
        return QtInfoMsg;
    if (s == "warn")
        return QtWarningMsg;
    if (s == "error")
        return QtCriticalMsg;
    throw Core::Exception(Core::StdError::IllegalArgument, QString("<539f4995> Unsupported log level: %1").arg(value));
}

bool isLevelEnabled(QtMsgType level, QtMsgType currentLogLevel)
{
    switch (level) {
        case QtDebugMsg:
            return currentLogLevel == QtDebugMsg;
        case QtInfoMsg:
            return currentLogLevel == QtDebugMsg || currentLogLevel == QtInfoMsg;
        case QtWarningMsg:
            return currentLogLevel == QtDebugMsg || currentLogLevel == QtInfoMsg || currentLogLevel == QtWarningMsg;
        case QtCriticalMsg:
            return currentLogLevel == QtDebugMsg || currentLogLevel == QtInfoMsg || currentLogLevel == QtWarningMsg
                || currentLogLevel == QtCriticalMsg;
        case QtFatalMsg:
            return currentLogLevel == QtDebugMsg || currentLogLevel == QtInfoMsg || currentLogLevel == QtWarningMsg
                || currentLogLevel == QtCriticalMsg || currentLogLevel == QtFatalMsg;
        default:
            throw Core::Exception(Core::StdError::InternalError, "<2e070076>");
    }
}

}

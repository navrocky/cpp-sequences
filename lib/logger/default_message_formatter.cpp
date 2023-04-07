#include "default_message_formatter.h"

#include <QDateTime>

#include <lib/core/exception.h>

namespace Log {

QString getLevelName(QtMsgType level)
{
    switch (level) {
        case QtDebugMsg:
            return "DEBUG";
        case QtInfoMsg:
            return "INFO ";
        case QtWarningMsg:
            return "WARN ";
        case QtCriticalMsg:
            return "ERROR";
        case QtFatalMsg:
            return "FATAL";
        default:
            throw Core::Exception(Core::StdError::InternalError, "<6603acd0>");
    }
}

Qt::GlobalColor getLevelColor(QtMsgType level)
{
    switch (level) {
        case QtDebugMsg:
            return Qt::gray;
        case QtInfoMsg:
            return Qt::cyan;
        case QtWarningMsg:
            return Qt::yellow;
        case QtCriticalMsg:
            return Qt::red;
        case QtFatalMsg:
            return Qt::red;
        default:
            throw Core::Exception(Core::StdError::InternalError, "<6603acd0>");
    }
}

std::vector<TextBlock> DefaultMessageFormatter::formatMessage(const Message& msg)
{
    std::vector<TextBlock> result;

    auto dateTime = QDateTime::currentDateTimeUtc();

    result.push_back(TextBlock { dateTime.toString(Qt::ISODateWithMs) + " " });
    result.push_back(TextBlock { QString("(TH:%1) ").arg(msg.threadNumber, 4, 10, QLatin1Char('0')) });
    result.push_back(TextBlock { "[" });
    result.push_back(TextBlock { getLevelName(msg.level), getLevelColor(msg.level) });
    result.push_back(TextBlock { "] " });
    result.push_back(TextBlock { QString("%1: ").arg(msg.ctx.category), Qt::white });
    result.push_back(TextBlock { msg.msg });
    return result;
}

}

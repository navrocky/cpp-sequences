#include "logger.h"

#include <QCoreApplication>
#include <QLoggingCategory>
#include <QRegularExpression>

#include <lib/core/exception.h>
#include <lib/logger/console_appender.h>
#include <lib/logger/default_message_formatter.h>
#include <lib/logger/file_appender.h>
#include <lib/logger/handler.h>
#include <lib/logger/log_level.h>

namespace Configuration {

namespace {
Q_LOGGING_CATEGORY(log, "Logger")
}

struct Logger::Impl {
    Log::HandlerPtr handler;
    Log::MessageFormatterPtr formatter;
    std::shared_ptr<Log::ConsoleAppender> consoleAppender;
};

Logger::Logger()
    : d(new Impl)
{
    init();
}

Log::ConsoleAppender::ColorMode stringToColorMode(const QString& v)
{
    auto s = v.toLower().trimmed();
    if (s == "on")
        return Log::ConsoleAppender::ColorsOn;
    if (s == "off")
        return Log::ConsoleAppender::ColorsOff;
    if (s == "auto")
        return Log::ConsoleAppender::ColorsAuto;
    throw Core::IllegalArgumentException(QString("<7470e369> Unsupported 'colors' value: %1").arg(v));
}

void Logger::applyConfig(const Core::Options& opts)
{
    init();
    auto group = opts.getGroup("log");

    QString colorMode;
    if (group.get("colors", colorMode))
        d->consoleAppender->setColorMode(stringToColorMode(colorMode));

    QString level;
    if (group.get("level", level))
        d->handler->setLogLevel(Log::logLevelFromString(level));

    QString dir;
    if (group.get("dir", dir)) {
        static const QRegularExpression rx("[- !?\"']");

        auto defaultBaseName = QCoreApplication::applicationName().toLower().replace(rx, "-").trimmed();
        QString baseName = group.getOrDefault("baseName", defaultBaseName);

        auto maxSize = group.getOrDefault("maxSize", (size_t)1024 * 1024);

        auto maxCount = group.getOrDefault("maxCount", 10);

        qCDebug(log).nospace() << "<01e226bf> File logging enabled: baseName=" << baseName << ", dir=" << dir
                               << ", maxSize=" << maxSize << ", maxCount=" << maxCount;
        auto appender = std::make_shared<Log::FileAppender>(d->formatter, baseName, dir, maxSize, maxCount);
        d->handler->addAppender(appender);
    }
}

void Logger::init()
{
    d->handler.reset();
    d->formatter = std::make_shared<Log::DefaultMessageFormatter>();
    d->handler = std::make_shared<Log::Handler>();
    d->consoleAppender = std::make_shared<Log::ConsoleAppender>(d->formatter);
    d->handler->addAppender(d->consoleAppender);
}
}

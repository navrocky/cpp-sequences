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
    d->formatter = std::make_shared<Log::DefaultMessageFormatter>();
    d->handler = std::make_shared<Log::Handler>();
    d->consoleAppender = std::make_shared<Log::ConsoleAppender>(d->formatter);
    d->handler->addAppender(d->consoleAppender);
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
    throw Core::Exception(QString("<7470e369> Unsupported 'colors' value: %1").arg(v));
}

void Logger::applyConfig(const Core::Config& config)
{
    auto m = config["log"].toMap();

    QString baseName
        = QCoreApplication::applicationName().toLower().replace(QRegularExpression("[- !?\"']"), "-").trimmed();
    QString dir;
    size_t maxSize = 1024 * 1024;
    int maxCount = 10;

    for (const auto& k : m.keys()) {
        if (k == "colors") {
            d->consoleAppender->setColorMode(stringToColorMode(Core::requireString(m, k)));
        } else if (k == "level") {
            d->handler->setLogLevel(Log::logLevelFromString(m[k].toString()));
        } else if (k == "baseName") {
            baseName = Core::requireString(m, k);
        } else if (k == "dir") {
            dir = Core::requireString(m, k);
        } else if (k == "maxSize") {
            bool ok;
            maxSize = m[k].toLongLong(&ok);
            if (!ok || maxSize == 0)
                throw Core::Exception("<2aa61984> 'maxSize' cannot be empty");
        } else if (k == "maxCount") {
            bool ok;
            maxCount = m[k].toInt(&ok);
            if (!ok || maxCount == 0)
                throw Core::Exception("<1ff8e849> 'maxCount' cannot be empty");
        } else {
            throw Core::Exception(QString("<f7e77793> Unknown key in log section: %1").arg(k));
        }
    }

    if (!dir.isEmpty()) {
        qCDebug(log).nospace() << "<01e226bf> File logging enabled: baseName=" << baseName << ", dir=" << dir
                               << ", maxSize=" << maxSize << ", maxCount=" << maxCount;
        auto appender = std::make_shared<Log::FileAppender>(d->formatter, baseName, dir, maxSize, maxCount);
        d->handler->addAppender(appender);
    }
}

}

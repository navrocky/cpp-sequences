#include "logger.h"

#include <QCoreApplication>
#include <QLoggingCategory>
#include <QRegularExpression>

#include <lib/core/class_logger.h>
#include <lib/core/exception.h>
#include <lib/logger/console_appender.h>
#include <lib/logger/default_message_formatter.h>
#include <lib/logger/file_appender.h>
#include <lib/logger/handler.h>
#include <lib/logger/log_level.h>

CLASS_LOGGER(Configuration::Logger)

namespace Configuration {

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

void Logger::applyConfig(const Config::ConfigNode& rootNode)
{
    init();
    auto logNode = rootNode["log"];

    if (auto v = logNode["colors"].getOptional<QString>())
        d->consoleAppender->setColorMode(stringToColorMode(*v));

    if (auto v = logNode["level"].getOptional<QString>())
        d->handler->setLogLevel(Log::logLevelFromString(*v));

    if (auto dir = logNode["dir"].getOptional<QString>()) {
        static const QRegularExpression rx("[- !?\"']");

        auto defaultBaseName = QCoreApplication::applicationName().toLower().replace(rx, "-").trimmed();
        QString baseName = logNode["baseName"].getOrDefault(defaultBaseName);

        auto maxSize = logNode["maxSize"].getOrDefault((size_t)1024 * 1024);

        auto maxCount = logNode["maxCount"].getOrDefault(10);

        qCDebug(log).nospace() << "<01e226bf> File logging enabled: baseName=" << baseName << ", dir=" << *dir
                               << ", maxSize=" << maxSize << ", maxCount=" << maxCount;
        auto appender = std::make_shared<Log::FileAppender>(d->formatter, baseName, *dir, maxSize, maxCount);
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

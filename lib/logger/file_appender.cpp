#include "file_appender.h"

#include <QCoreApplication>
#include <QDir>
#include <QRegularExpression>
#include <QTextStream>

#include <lib/core/exception.h>

#include "message_formatter.h"

namespace Log {

FileAppender::FileAppender(const MessageFormatterPtr& formatter, const QString& baseName, const QString& dir,
    size_t maxFileSize, int maxFileCount)
    : formatter(formatter)
    , dir(dir)
    , maxFileSize(maxFileSize)
    , maxFileCount(maxFileCount)
    , baseName(baseName)
{
}

void FileAppender::append(const Message& msg)
{
    std::lock_guard<std::mutex> lock(mutex);

    auto blocks = formatter->formatMessage(msg);
    auto file = getFile();
    QTextStream stream(file.get());
    for (const auto& b : blocks) {
        stream << b.text;
    }
    stream << "\n";
}

bool FileAppender::isRotationNeeded(const QFile& f)
{
    return f.exists() && static_cast<size_t>(f.size()) >= maxFileSize;
}

void FileAppender::rotate()
{
    QFile f;
    for (int i = maxFileCount - 1; i > 0; i--) {
        auto from = getFileName(i - 1);
        auto to = getFileName(i);
        if (f.exists(to) && !f.remove(to))
            throw Core::Exception(Core::StdError::InternalError, QString("<5a35e351> Cannot delete file: %1").arg(to));
        if (f.exists(from) && !f.rename(from, to))
            throw Core::Exception(
                Core::StdError::InternalError, QString("<fd2dbd18> Cannot rename file: %1 to: %2").arg(from, to));
    }
}

std::shared_ptr<QFile> FileAppender::getFile()
{
    if (!file) {
        ensureDirCreated();
        if (isRotationNeeded(QFile(getFileName(0))))
            rotate();
        auto fn = getFileName(0);
        auto f = std::make_shared<QFile>(fn);
        if (!f->open(QIODevice::WriteOnly | QIODevice::Append))
            throw Core::Exception(Core::StdError::InternalError, QString("<1aa9ce52> Cannot create file: %1").arg(fn));
        file = f;
    }

    if (isRotationNeeded(*file)) {
        rotate();
        file.reset();
        return getFile();
    }

    return file;
}

void FileAppender::ensureDirCreated()
{
    QDir d;
    if (d.exists(dir))
        return;
    if (!d.mkpath(dir))
        throw Core::Exception(
            Core::StdError::InternalError, QString("<033d5f7c> Cannot create directory for logs: %1").arg(dir));
}

QString FileAppender::getFileName(int index)
{
    QDir d(dir);
    auto name = baseName;
    if (index > 0)
        name += QString(".%1").arg(index);
    name += ".log";
    return d.absoluteFilePath(name);
}

}

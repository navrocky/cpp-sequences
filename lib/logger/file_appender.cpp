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

void FileAppender::append(QtMsgType level, const QMessageLogContext& ctx, const QString& msg)
{
    std::lock_guard<std::mutex> lock(mutex);

    auto blocks = formatter->formatMessage(level, ctx, msg);
    auto file = getFile();
    QTextStream stream(file.get());
    for (const auto& b : blocks) {
        stream << b.text;
    }
    stream << "\n";
}

void FileAppender::tryRotate()
{
    QFile curFile(getFileName(0));
    if (!curFile.exists() || static_cast<size_t>(curFile.size()) < maxFileSize)
        return;
    QFile f;
    for (int i = maxFileCount - 1; i > 0; i--) {
        auto from = getFileName(i - 1);
        auto to = getFileName(i);
        if (f.exists(to) && !f.remove(to))
            throw Core::Exception(QString("<5a35e351> Cannot delete file: %1").arg(to));
        if (f.exists(from) && !f.rename(from, to))
            throw Core::Exception(QString("<fd2dbd18> Cannot rename file: %1 to: %2").arg(from, to));
    }
}

std::shared_ptr<QFile> FileAppender::getFile()
{
    ensureDirCreated();
    tryRotate();
    auto fn = getFileName(0);
    auto f = std::make_shared<QFile>(fn);
    if (!f->open(QIODevice::WriteOnly | QIODevice::Append))
        throw Core::Exception(QString("<1aa9ce52> Cannot create file: %1").arg(fn));
    return f;
}

void FileAppender::ensureDirCreated()
{
    QDir d;
    if (d.exists(dir))
        return;
    if (!d.mkpath(dir))
        throw Core::Exception(QString("<033d5f7c> Cannot create directory for logs: %1").arg(dir));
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

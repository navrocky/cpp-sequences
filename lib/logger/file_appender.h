#pragma once

#include <mutex>

#include <QFile>

#include "appender.h"
#include "definitions.h"

namespace Log {
class FileAppender : public Appender {
public:
    FileAppender(const MessageFormatterPtr& formatter, const QString& baseName, const QString& dir, size_t maxFileSize,
        int maxFileCount);

    void append(const Message& msg) override;

private:
    bool isRotationNeeded(const QFile& f);
    void rotate();
    std::shared_ptr<QFile> getFile();
    void ensureDirCreated();
    QString getFileName(int index);

    MessageFormatterPtr formatter;
    QString dir;
    size_t maxFileSize;
    int maxFileCount;
    std::mutex mutex;
    QString baseName;
    std::shared_ptr<QFile> file;
};

}

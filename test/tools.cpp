#include "tools.h"

#include <QFile>

#include <lib/core/exception.h>
#include <lib/core/finalize.h>

#define xstr(s) str(s)
#define str(s) #s

QString getResourceFilePath(const QString& name) { return QString::fromLocal8Bit(xstr(RESOURCES_DIR)) + "/" + name; }

QByteArray readResource(const QString& name)
{
    QFile f(getResourceFilePath(name));
    if (!f.open(QFile::ReadOnly))
        throw Core::InternalErrorException(QString("<bb18aa4> Cannot read resource: %1").arg(name));
    auto data = f.readAll();
    if (f.error() != QFileDevice::NoError) {
        throw Core::InternalErrorException(QString("<3073e635> File reading error: %1").arg(f.errorString()));
    }
    return data;
}

void writeFile(const QString& name, const QByteArray& data)
{
    QFile f(name);
    if (!f.open(QFile::WriteOnly))
        throw Core::InternalErrorException(QString("<8a25d327> Cannot open file for write: %1").arg(name));
    if (f.write(data) != data.size())
        throw Core::InternalErrorException("<0e693ce0> Cannot write data");
}

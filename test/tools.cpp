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

#include "tools.h"

#include <QFile>

#include <lib/core/exception.h>
#include <lib/core/finalize.h>

QByteArray readResource(const QString& name)
{
    QFile f(QString(":/test_resources/%1").arg(name));
    if (!f.open(QFile::ReadOnly))
        throw Core::InternalErrorException(QString("<bb18aa4> Cannot read resource: %1").arg(name));
    auto data = f.readAll();
    if (f.error() != QFileDevice::NoError) {
        throw Core::InternalErrorException(QString("<3073e635> File reading error: %1").arg(f.errorString()));
    }
    return data;
}

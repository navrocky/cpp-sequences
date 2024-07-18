#include "users.h"

#include <QCryptographicHash>

QString Auth::calcPasswordSha256(const QString& v)
{
    QCryptographicHash hash(QCryptographicHash::Sha256);
    hash.addData(v.toUtf8());
    return QString::fromLatin1(hash.result().toHex());
}

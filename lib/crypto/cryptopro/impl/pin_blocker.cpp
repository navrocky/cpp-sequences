#include "pin_blocker.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

void PinBlocker::block(const QString& certAlias, const QString& pin)
{
    QMutexLocker lock(&mutex);
    blockedPins.insert(getKey(certAlias, pin));
}

bool PinBlocker::isBlocked(const QString& certAlias, const QString& pin)
{
    QMutexLocker lock(&mutex);
    return blockedPins.find(getKey(certAlias, pin)) != blockedPins.end();
}

QString PinBlocker::getKey(const QString& certAlias, const QString& pin) const { return certAlias + "&" + pin; }

}
}
}

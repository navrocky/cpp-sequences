#pragma once

#include <set>

#include <QMutex>
#include <QString>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class PinBlocker {
public:
    void block(const QString& certAlias, const QString& pin);
    bool isBlocked(const QString& certAlias, const QString& pin);

private:
    QString getKey(const QString& certAlias, const QString& pin) const;
    std::set<QString> blockedPins;
    QMutex mutex;
};

}
}
}

#pragma once

#include <set>

#include <QMutex>
#include <QString>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

/// Данный класс содержит список заблокированных крипто-контейнеров.
/// В этот список добавляются контейнеры при неправильно указанном PIN. Это превентивная защита,
/// позволяет избежать проблемы с исчерпанием попыток неправильного ввода PIN.
/// В случае обнаружения ошибки контейнер блокируется до последующего перезапуска signer.
class PinBlocker {
public:
    /// Заблокировать доступ к контейнеру certAlias с указанным pin
    void block(const QString& certAlias, const QString& pin);
    /// Проверить наличие блокировки для контейнера и pin
    bool isBlocked(const QString& certAlias, const QString& pin);

private:
    QString getKey(const QString& certAlias, const QString& pin) const;
    std::set<QString> blockedPins;
    QMutex mutex;
};

}
}
}

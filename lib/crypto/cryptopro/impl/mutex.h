#pragma once

#include <QMutex>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

/// Управляемый мьютекс, используется для включения блокировки параллельного исполнения запросов
class Mutex {
public:
    /// RAII блокировка мьютекса
    class Lock {
    public:
        Lock(QMutex* m);
        Lock(const Lock&) = delete;
        Lock(Lock&&);
        ~Lock();

    private:
        QMutex* m = nullptr;
    };

    Mutex(bool enabled);

    /// Взятие блокировки на мьютекс
    Lock getLock();

private:
    bool enabled;
    QMutex mutex;
};

}
}
}

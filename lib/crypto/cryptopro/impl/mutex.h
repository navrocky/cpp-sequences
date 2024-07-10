#pragma once

#include <QMutex>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class Mutex {
public:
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

    Lock getLock();

private:
    bool enabled;
    QMutex mutex;
};

}
}
}

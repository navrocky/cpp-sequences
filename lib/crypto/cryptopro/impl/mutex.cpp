#include "mutex.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

Mutex::Mutex(bool enabled)
    : enabled(enabled)
{
}

Mutex::Lock Mutex::getLock() { return Lock(enabled ? &mutex : nullptr); }

Mutex::Lock::Lock(QMutex* m)
    : m(m)
{
    if (m)
        m->lock();
}

Mutex::Lock::Lock(Lock&& l)
{
    m = l.m;
    l.m = nullptr;
}

Mutex::Lock::~Lock()
{
    if (m)
        m->unlock();
}

}
}
}

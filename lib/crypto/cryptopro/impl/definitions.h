#pragma once

#include <memory>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class Mutex;
using MutexPtr = std::shared_ptr<Mutex>;

}
}
}

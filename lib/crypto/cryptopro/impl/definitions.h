#pragma once

#include <memory>
#include <lib/core/pointers.h>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

struct Config;
using ConfigPtr = std::shared_ptr<Config>;

DEFINE_CLASS_POINTER(KeyContainersFileStore)

class Mutex;
using MutexPtr = std::shared_ptr<Mutex>;

class CryptoContextProvider;
using CryptoContextProviderPtr = std::shared_ptr<CryptoContextProvider>;

DEFINE_CLASS_POINTER(KeyContainersEnumerator);

}
}
}

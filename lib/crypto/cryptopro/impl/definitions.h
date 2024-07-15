#pragma once

#include <memory>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

struct Config;
using ConfigPtr = std::shared_ptr<const Config>;

class KeyContainersFileStore;
using KeyContainersFileStorePtr = std::shared_ptr<KeyContainersFileStore>;

class Mutex;
using MutexPtr = std::shared_ptr<Mutex>;

class CryptoContextProvider;
using CryptoContextProviderPtr = std::shared_ptr<CryptoContextProvider>;

}
}
}

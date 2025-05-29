#pragma once

#include <lib/core/pointers.h>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

DEFINE_STRUCT_POINTER(Config)
DEFINE_CLASS_POINTER(KeyContainersFileStore)
DEFINE_CLASS_POINTER(Mutex)
DEFINE_CLASS_POINTER(CryptoContextProvider)
#ifdef USE_CRYPTOPRO_DSS
DEFINE_CLASS_POINTER(DssSlaveClient)
#endif

}
}
}

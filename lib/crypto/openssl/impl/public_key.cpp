#include "public_key.h"

#include <openssl/evp.h>

namespace Crypto {
namespace OpenSSL {
namespace Impl {

PublicKey::PublicKey(EVP_PKEY* key)
    : key(key)
{
}

PublicKey::~PublicKey() { EVP_PKEY_free(key); }

}
}
}

#pragma once

#include <memory>

#include <openssl/ossl_typ.h>

namespace Crypto {
namespace OpenSSL {
namespace Impl {

class PublicKey;
using PublicKeyPtr = std::shared_ptr<const PublicKey>;

class PublicKey {
public:
    PublicKey(EVP_PKEY* key);
    ~PublicKey();

    EVP_PKEY* getKey() const { return key; }

private:
    EVP_PKEY* key;
};

}
}
}

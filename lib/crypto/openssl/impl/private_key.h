#pragma once

#include <memory>
#include <openssl/evp.h>

#include <QByteArray>

#include "config.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

class PrivateKey;
using PrivateKeyPtr = std::shared_ptr<const PrivateKey>;

class PrivateKey {
public:
    PrivateKey(EVP_PKEY* key);
    ~PrivateKey();

    static PrivateKeyPtr readByName(const ConfigPtr& config, const QString& name);

    EVP_PKEY* getKey() const { return key; }

private:
    static PrivateKeyPtr readPEM(const QByteArray& data, const QString& name);

    EVP_PKEY* key;
};

}
}
}

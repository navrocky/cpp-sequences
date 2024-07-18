#pragma once

#include <openssl/evp.h>

#include <QByteArray>

#include "config.h"
#include "definitions.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

class PrivateKey {
public:
    PrivateKey(EVP_PKEY* key);
    ~PrivateKey();

    static PrivateKeyPtr tryReadByName(const ConfigPtr& config, const QString& name);
    static PrivateKeyPtr readPEM(const QByteArray& data, const QString& name);
    static bool isPEMKey(const QByteArray& data);

    EVP_PKEY* getKey() const { return key; }

private:

    EVP_PKEY* key;
};

}
}
}

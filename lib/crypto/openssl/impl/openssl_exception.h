#pragma once

#include <lib/core/exception.h>

namespace Crypto {
namespace OpenSSL {
namespace Impl {

class OpenSSLException : public Core::Exception {
public:
    OpenSSLException(int errorCode, const QString& type, const QString& message);
    OpenSSLException(const QString& type, const QString& message);
    OpenSSLException(int errorCode, const QString& message);
    OpenSSLException(const QString& message);
};

}
}
}

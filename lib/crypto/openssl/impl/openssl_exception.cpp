#include "openssl_exception.h"

#include <openssl/err.h>

namespace Crypto {
namespace OpenSSL {
namespace Impl {

namespace {
QString getErrorString(unsigned long errorCode)
{
    QByteArray ba(1000, 0);
    ERR_error_string_n(errorCode, ba.data(), ba.size());
    return QString::fromUtf8(ba.data());
}
}

OpenSSLException::OpenSSLException(int errorCode, const QString& type, const QString& message)
    : Core::Exception(type,
          QString("%1, error: 0x%2, %3")
              .arg(message)
              .arg(errorCode, 8, 16, QLatin1Char('0'))
              .arg(getErrorString(errorCode)))
{
}

OpenSSLException::OpenSSLException(const QString& type, const QString& message)
    : OpenSSLException(ERR_get_error(), type, message)
{
}

OpenSSLException::OpenSSLException(int errorCode, const QString& message)
    : OpenSSLException(errorCode, Core::StdError::InternalError, message)
{
}

OpenSSLException::OpenSSLException(const QString& message)
    : OpenSSLException(Core::StdError::InternalError, message)
{
}

}
}
}

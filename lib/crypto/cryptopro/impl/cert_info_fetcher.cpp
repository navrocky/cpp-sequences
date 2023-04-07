#include "cert_info_fetcher.h"

#include <lib/core/finalize.h>

#include "tools.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

CertInfoFetcher::CertInfoFetcher(const ConfigPtr& config)
    : config(config)
{
}

QByteArray CertInfoFetcher::getBody(const QString& certAlias) const
{
    auto prov = createContext(config, certAlias);
    HCRYPTKEY hKey;
    if (!CryptGetUserKey(*prov, AT_SIGNATURE, &hKey))
        throw CPCSPException(Core::StdError::InternalError, "<a4be2cc5>");
    finalize { CryptDestroyKey(hKey); };

    DWORD certSize;

    if (!CryptGetKeyParam(hKey, KP_CERTIFICATE, nullptr, &certSize, 0))
        throw CPCSPException(Core::StdError::InternalError, "<08a68c9c>");

    QByteArray cert(certSize, 0);

    if (!CryptGetKeyParam(hKey, KP_CERTIFICATE, (BYTE*)cert.data(), &certSize, 0))
        throw CPCSPException(Core::StdError::InternalError, "<91e001a9>");

    return cert;
}

}
}
}

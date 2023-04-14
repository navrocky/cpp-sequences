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
    auto cert = loadCertFromStore(config, certAlias);
    if (cert.isNotEmpty())
        return QByteArray((const char*)(*cert)->pbCertEncoded, (*cert)->cbCertEncoded);

    auto prov = createProvider(config, certAlias);

    HCRYPTKEY hKey;
    if (!CryptGetUserKey(*prov, AT_SIGNATURE, &hKey))
        throw CPCSPException("<a4be2cc5>");
    finalize { CryptDestroyKey(hKey); };

    DWORD certSize;

    if (!CryptGetKeyParam(hKey, KP_CERTIFICATE, nullptr, &certSize, 0))
        throw CPCSPException("<08a68c9c>");

    QByteArray result(certSize, 0);

    if (!CryptGetKeyParam(hKey, KP_CERTIFICATE, (BYTE*)result.data(), &certSize, 0))
        throw CPCSPException("<91e001a9>");

    return result;
}

}
}
}

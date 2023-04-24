#include "cert_info_fetcher.h"

#include <openssl/x509.h>

#include "x509_certificate.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

CertInfoFetcher::CertInfoFetcher(const ConfigPtr& config)
    : config(config)
{
}

CertInfoFetcher::Info CertInfoFetcher::get(const QString& requestId, const QString& certAlias) const
{
    auto cert = X509Certificate::readByName(config, certAlias);

    CertInfoFetcher::Info info;
    info.body = cert->getBody();
    info.signatureAlgOid = cert->getSignAlgOid();
    info.serial = cert->getSerial();
    info.subject = cert->getSubject();
    info.issuer = cert->getIssuer();
    info.notAfter = cert->notAfter();
    info.notBefore = cert->notBefore();
    return info;
}

}
}
}

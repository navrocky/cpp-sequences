#include "cert_info_fetcher.h"

#include <openssl/x509.h>

#include "x509_cert_repository.h"
#include "x509_certificate.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

CertInfoFetcher::CertInfoFetcher(const Opts& opts)
    : opts(opts)
{
}

CertInfoFetcher::Info CertInfoFetcher::get(const ContextPtr& ctx, const QString& certAlias) const
{
    auto cert = opts.certKeyRepo->getCertByName(ctx, certAlias);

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

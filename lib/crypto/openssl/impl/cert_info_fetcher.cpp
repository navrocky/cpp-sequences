#include "cert_info_fetcher.h"

#include <openssl/x509.h>

#include "x509_cert_repository.h"
#include "x509_certificate.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {
namespace {
CertInfoFetcher::Info getInfo(const X509Certificate& cert)
{
    CertInfoFetcher::Info info;
    info.body = cert.getBody();
    info.signatureAlgOid = cert.getSignAlgOid();
    info.serial = cert.getSerial();
    info.subject = cert.getSubject();
    info.issuer = cert.getIssuer();
    info.notAfter = cert.notAfter();
    info.notBefore = cert.notBefore();
    return info;
}
}

CertInfoFetcher::CertInfoFetcher(const Opts& opts)
    : opts(opts)
{
}

CertInfoFetcher::Info CertInfoFetcher::getByData(const ContextPtr& ctx, const QByteArray& cert) const
{
    auto c = X509Certificate::readDER(cert);
    return getInfo(*c);
}

CertInfoFetcher::Info CertInfoFetcher::get(const ContextPtr& ctx, const QString& certAlias) const
{
    auto cert = opts.certKeyRepo->getCertByName(ctx, certAlias);
    return getInfo(*cert);
}

}
}
}

#include "cms_signer.h"

#include <openssl/cms.h>
#include <openssl/err.h>

#include <lib/core/finalize.h>

#include "openssl_exception.h"
#include "private_key.h"
#include "tools.h"
#include "x509_cert_repository.h"
#include "x509_certificate.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

CMSSigner::CMSSigner(const Opts& opts)
    : opts(opts)
{
}

Data CMSSigner::sign(const ContextPtr& ctx, const Data& data, const QString& certAlias) const
{
    auto cert = opts.certKeyRepo->getCertByName(ctx, certAlias);
    // проверяем валидность сертификата
    checkCertificateValidityPeriod(cert);

    auto pKey = opts.certKeyRepo->getKeyByName(ctx, certAlias);
    auto bio = bioFromData(data);

    auto contentInfo = CMS_sign(cert->getCert(), pKey->getKey(), nullptr, *bio, CMS_DETACHED | CMS_BINARY);
    if (!contentInfo)
        throw OpenSSLException("<e0a34200> CMS_sign failed");
    finalize { CMS_ContentInfo_free(contentInfo); };

    auto size = i2d_CMS_ContentInfo(contentInfo, nullptr);
    if (size < 0)
        throw OpenSSLException("<f62b68f1> i2d_CMS_ContentInfo failed");

    Data signature(size, 0);
    auto buf = (unsigned char*)signature.data();
    if (i2d_CMS_ContentInfo(contentInfo, &buf) != size)
        throw OpenSSLException("<2dfc068b> i2d_CMS_ContentInfo failed");

    return signature;
}

bool CMSSigner::verify(const ContextPtr& ctx, const Data& data, const Data& signature, const QString& certAlias) const
{
    auto cert = opts.certKeyRepo->getCertByName(ctx, certAlias);

    // проверяем валидность сертификата
    checkCertificateValidityPeriod(cert);

    auto dataBio = bioFromData(data);

    auto signPtr = (const unsigned char*)signature.data();
    auto contentInfo = d2i_CMS_ContentInfo(nullptr, &signPtr, signature.size());
    if (!contentInfo)
        throw OpenSSLException("<d57005e0> d2i_CMS_ContentInfo failed");
    finalize { CMS_ContentInfo_free(contentInfo); };

    int res = CMS_verify(contentInfo, nullptr, nullptr, *dataBio, nullptr, CMS_NO_SIGNER_CERT_VERIFY | CMS_BINARY);
    if (res != 1) {
        auto error = ERR_get_error();
        if (error != 0x2e09a09e)
            throw OpenSSLException(error, "<f7c59ebf> Verification failed");
        return false;
    }

    return true;
}

}
}
}

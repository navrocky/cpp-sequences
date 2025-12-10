#pragma once

#include <lib/core/required_ptr.h>

#include "../../cert_info_fetcher.h"
#include "definitions.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

class CertInfoFetcher : public Crypto::CertInfoFetcher {
public:
    struct Opts {
        RequiredPtr<X509CertKeyRepository> certKeyRepo;
    };

    CertInfoFetcher(const Opts& opts);
    virtual ~CertInfoFetcher() { }

    Info get(const ContextPtr& ctx, const QString& certAlias) const override;
    Info getByData(const ContextPtr& ctx, const QByteArray& cert) const override;

private:
    Opts opts;
};
}
}
}

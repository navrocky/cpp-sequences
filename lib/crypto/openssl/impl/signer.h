#pragma once

#include <lib/core/required_ptr.h>

#include "../../signer.h"
#include "definitions.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

class Signer : public Crypto::Signer {
public:
    struct Opts {
        RequiredPtr<X509CertKeyRepository> certKeyRepo;
    };

    Signer(const Opts& opts);

    Data sign(
        const ContextPtr& ctx, const Data& data, const QString& certAlias, const SignOpts& signOpts) const override;
    Data signHash(const ContextPtr& ctx, const Data& hashData, const QString& certAlias,
        const SignHashOpts& signHashOpts) const override;
    bool verify(const ContextPtr& ctx, const Data& data, const Data& signature, const QString& certAlias,
        const VerifyOpts& verifyOpts) const override;
    bool verify(const ContextPtr& ctx, const Data& data, const Data& signature, const Data& cert,
        const VerifyOpts& verifyOpts) const override;
    bool verifyHash(const ContextPtr& ctx2, const Data& hash, const Data& signature, const QString& certAlias,
        const VerifyOpts& opts) const override;

private:
    Opts opts;
};
}
}
}

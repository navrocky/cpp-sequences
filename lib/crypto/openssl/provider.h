#pragma once

#include <lib/core/config.h>

#include "../provider.h"

namespace Crypto {
namespace OpenSSL {

namespace Impl {
class Config;
using ConfigPtr = std::shared_ptr<const Config>;
}

class Provider : public Crypto::Provider {
public:
    Provider(const Core::ConfigNode& config);
    ~Provider();

    static QString name() { return "openssl"; }

    static void globalInitialize();
    static void globalFinalize();

    DigestPtr getDigest() const override;
    SignerPtr getSigner() const override;
    CMSSignerPtr getCMSSigner() const override;
    CertInfoFetcherPtr getCertInfoFetcher() const override;

private:
    void init(const Impl::ConfigPtr& config);

    DigestPtr digest;
    SignerPtr signer;
    CMSSignerPtr cmsSigner;
    CertInfoFetcherPtr certInfoFetcher;
};

}
}

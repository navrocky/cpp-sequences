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
    Provider(const ProviderOpts& opts);
    ~Provider();

    static QString name() { return "openssl"; }

    static void globalInitialize();
    static void globalFinalize();

    DigestPtr getDigest() const override;
    SignerPtr getSigner() const override;
    CMSSignerPtr getCMSSigner() const override;
    CertInfoFetcherNNPtr getCertInfoFetcher() const override;
    KeyContainersPtr getKeyContainers() const override;

    void start() override;

private:
    void init(const Impl::ConfigPtr& config);

    std::shared_ptr<const Digest> digest;
    std::shared_ptr<const Signer> signer;
    std::shared_ptr<const CMSSigner> cmsSigner;
    CertInfoFetcherPtr certInfoFetcher;
    std::shared_ptr<KeyContainers> keyContainers;
};
}
}

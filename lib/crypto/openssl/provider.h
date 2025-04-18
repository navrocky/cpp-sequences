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

    DigestNNPtr getDigest() const override;
    SignerNNPtr getSigner() const override;
    CMSSignerNNPtr getCMSSigner() const override;
    CertInfoFetcherNNPtr getCertInfoFetcher() const override;
    KeyContainersNNPtr getKeyContainers() const override;
    RemovableKeyContainersNNPtr getRemovableKeyContainers() const override;

#ifdef USE_CRYPTOPRO_DSS
    CpDssNNPtr getCpDss() const override;
#endif

    void start() override;

private:
    void init(const Impl::ConfigPtr& config);

    std::shared_ptr<Digest> digest;
    std::shared_ptr<Signer> signer;
    std::shared_ptr<CMSSigner> cmsSigner;
    CertInfoFetcherPtr certInfoFetcher;
    std::shared_ptr<KeyContainers> keyContainers;
    std::shared_ptr<RemovableKeyContainers> removableKeyContainers;
};
}
}

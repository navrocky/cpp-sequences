#pragma once

#include <lib/core/config.h>

#include "../provider.h"

namespace Crypto {
namespace CryptoPro {

class Provider : public Crypto::Provider {
public:
    Provider(const ProviderOpts& opts);

    static QString name() { return "csp"; }

    DigestPtr getDigest() const override { return digest; }
    SignerPtr getSigner() const override { return signer; }
    CMSSignerPtr getCMSSigner() const override { return cmsSigner; }
    CertInfoFetcherNNPtr getCertInfoFetcher() const override { return cpp::assume_not_null(certInfoFetcher); }
    KeyContainersPtr getKeyContainers() const override { return keyContainers; }

    void start() override;

private:
    DigestPtr digest;
    SignerPtr signer;
    CMSSignerPtr cmsSigner;
    CertInfoFetcherPtr certInfoFetcher;
    KeyContainersPtr keyContainers;
};

}
}

#pragma once

#include <lib/core/config.h>

#include "../provider.h"

namespace Crypto {
namespace CryptoPro {

class Provider : public Crypto::Provider {
public:
    Provider(const Core::ConfigNode& config);

    static QString name() { return "csp"; }

    DigestPtr getDigest() const override { return digest; }
    SignerPtr getSigner() const override { return signer; }
    CMSSignerPtr getCMSSigner() const override { return cmsSigner; }
    CertInfoFetcherPtr getCertInfoFetcher() const override { return certInfoFetcher; }
    KeyContainersPtr getKeyContainers() const override;

private:
    DigestPtr digest;
    SignerPtr signer;
    CMSSignerPtr cmsSigner;
    CertInfoFetcherPtr certInfoFetcher;
};

}
}

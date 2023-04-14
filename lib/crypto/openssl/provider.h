#pragma once

#include <lib/core/config.h>

#include "../provider.h"

namespace Crypto {
namespace OpenSSL {

class Provider : public Crypto::Provider {
public:
    Provider(const Core::Config& config);

    static QString name() { return "openssl"; }

    DigestPtr getDigest() const override;
    SignerPtr getSigner() const override;
    CMSSignerPtr getCMSSigner() const override;
    CertInfoFetcherPtr getCertInfoFetcher() const override;
};

}
}

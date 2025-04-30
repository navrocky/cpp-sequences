#pragma once

#include <lib/core/required_ptr.h>

#include "../../cms_signer.h"
#include "definitions.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

/// CMS подпись с использованием КриптоПРО CSP
class CMSSigner : public Crypto::CMSSigner {
public:
    struct Opts {
        MutexNNPtr mutex;
        CryptoContextProviderNNPtr cryptoContextProvider;
        CertificateValidatorNNPtr certificateValidator;
    };

    CMSSigner(const Opts& opts);

    Data sign(const ContextPtr& ctx, const Data& data, const QString& keyName) const override;
    bool verify(
        const ContextPtr& ctx, const Data& data, const Data& signature, const QString& keyName) const override;

private:
    Opts opts;
};

}
}
}

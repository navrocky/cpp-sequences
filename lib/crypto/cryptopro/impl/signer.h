#pragma once

#include <QString>

#include "../../signer.h"
#include "definitions.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

/// RAW подпись с использованием КриптоПРО CSP
class Signer : public Crypto::Signer {
public:
    struct Opts {
        ConfigPtr config;
        MutexNNPtr mutex;
        CryptoContextProviderNNPtr cryptoContextProvider;
        CertificateValidatorPtr certificateValidator;
    };

    Signer(const Opts& opts);

    Data sign(const ContextPtr& ctx, const Data& data, const QString& keyName, const SignOpts& signOpts) const override;
    Data signHash(const ContextPtr& ctx, const Data& hashData, const QString& keyName,
        const SignHashOpts& signHashOpts) const override;
    bool verify(const ContextPtr& ctx, const Data& data, const Data& signature, const QString& keyName,
        const VerifyOpts& verifyOpts) const override;
    bool verify(const ContextPtr& ctx, const Data& data, const Data& signature, const Data& cert,
        const VerifyOpts& verifyOpts) const override;
    bool verifyHash(const ContextPtr& ctx, const Data& hash, const Data& signature, const QString& keyName,
        const VerifyOpts& verifyOpts) const override;

private:
    Opts opts;
};
}
}
}

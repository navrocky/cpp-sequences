#pragma once

#include <QString>

#include <lib/core/required_ptr.h>

#include "../../signer.h"
#include "definitions.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class Signer : public Crypto::Signer {
public:
    struct Opts {
        ConfigPtr config;
        RequiredPtr<Mutex> m;
        RequiredPtr<CryptoContextProvider> cryptoContextProvider;
    };

    Signer(const Opts& opts);

    Data sign(const ContextPtr& ctx, const Data& data, const QString& certAlias) const override;
    Data signHash(const ContextPtr& ctx, const Data& hashData, const QString& certAlias) const override;
    bool verify(
        const ContextPtr& ctx, const Data& data, const Data& signature, const QString& certAlias) const override;
    bool verify(const ContextPtr& ctx, const Data& data, const Data& signature, const Data& cert) const override;

private:
    Opts opts;
};
}
}
}

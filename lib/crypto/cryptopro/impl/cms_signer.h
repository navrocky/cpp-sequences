#pragma once

#include <lib/core/required_ptr.h>

#include "../../cms_signer.h"
#include "definitions.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class CMSSigner : public Crypto::CMSSigner {
public:
    struct Opts {
        RequiredPtr<Config> config;
        RequiredPtr<Mutex> m;
        RequiredPtr<CryptoContextProvider> cryptoContextProvider;
    };

    CMSSigner(const Opts& opts);

    Data sign(const ContextPtr& ctx, const Data& data, const QString& certAlias) const override;
    bool verify(
        const ContextPtr& ctx, const Data& data, const Data& signature, const QString& certAlias) const override;

private:
    Opts opts;
};

}
}
}

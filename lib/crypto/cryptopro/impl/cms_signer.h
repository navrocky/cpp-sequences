#pragma once

#include "../../cms_signer.h"
#include "definitions.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class CMSSigner : public Crypto::CMSSigner {
public:
    CMSSigner(const ConfigPtr& config, const MutexPtr& m);

    Data sign(const ContextPtr& ctx, const Data& data, const QString& certAlias) const override;
    bool verify(
        const ContextPtr& ctx, const Data& data, const Data& signature, const QString& certAlias) const override;

private:
    ConfigPtr config;
    MutexPtr m;
};

}
}
}

#pragma once

#include "../../cms_signer.h"
#include "config.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class CMSSigner : public Crypto::CMSSigner {
public:
    CMSSigner(const ConfigPtr& config);

    Data sign(const QString& requestId, const Data& data, const QString& certAlias) const override;
    bool verify(
        const QString& requestId, const Data& data, const Data& signature, const QString& certAlias) const override;

private:
    ConfigPtr config;
};

}
}
}

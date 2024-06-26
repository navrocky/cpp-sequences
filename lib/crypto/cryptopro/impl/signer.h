#pragma once

#include <QString>

#include "../../signer.h"
#include "config.h"
#include "definitions.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class Signer : public Crypto::Signer {
public:
    Signer(const ConfigPtr& config, const MutexPtr& m);

    Data sign(const QString& requestId, const Data& data, const QString& certAlias) const override;
    bool verify(
        const QString& requestId, const Data& data, const Data& signature, const QString& certAlias) const override;
    bool verify(const QString& requestId, const Data& data, const Data& signature, const Data& cert) const override;

private:
    ConfigPtr config;
    MutexPtr m;
};

}
}
}

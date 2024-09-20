#pragma once

#include <lib/crypto/definitions.h>

#include "signer.h"

namespace XML {

class Smev3Signer : public Signer {
public:
    Smev3Signer(const Crypto::ProviderNNPtr& provider);

    QByteArray sign(const ContextPtr& ctx, const QByteArray& xml, const QString& references, const QString& target,
        const QString& cert, Algorithm algorithm) override;
    bool verify(const ContextPtr& ctx, const QByteArray& xml) override;

private:
    Crypto::ProviderNNPtr provider;
};

}

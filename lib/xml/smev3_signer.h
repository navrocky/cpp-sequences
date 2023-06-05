#pragma once

#include <lib/crypto/definitions.h>

#include "signer.h"

namespace XML {

class Smev3Signer : public Signer {
public:
    Smev3Signer(const Crypto::ProviderPtr& provider);

    QByteArray sign(const QString& requestId, const QByteArray& xml, const QString& references, const QString& target,
        const QString& cert, Algorithm algorithm) override;
    bool verify(const QString& requestId, const QByteArray& xml) override;

private:
    Crypto::ProviderPtr provider;
};

}

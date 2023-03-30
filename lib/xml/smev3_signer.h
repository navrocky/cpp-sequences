#pragma once

#include <lib/crypto/definitions.h>

#include "signer.h"

namespace XML {

class Smev3Signer : public Signer {
public:
    Smev3Signer(const Crypto::SignerPtr& signer);

    QByteArray sign(const QByteArray& xml, const QString& references, const QString& target) override;

private:
    Crypto::SignerPtr signer;
};

}

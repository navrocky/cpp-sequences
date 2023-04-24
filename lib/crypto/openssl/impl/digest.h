#pragma once

#include "../../digest.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

class Digest : public Crypto::Digest
{
public:
    Data calc(const QString& requestId, Crypto::Digest::Algorithm algorithm, const Data& data) const override;

    static QStringList validDigestNames();
};

}
}
}


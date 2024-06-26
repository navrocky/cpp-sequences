#pragma once

#include "../../digest.h"
#include "definitions.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class Digest : public Crypto::Digest {
public:
    Digest(MutexPtr m);

    Data calc(const QString& requestId, Crypto::Digest::Algorithm algorithm, const Data& data) const override;

private:
    MutexPtr m;
};

}
}
}

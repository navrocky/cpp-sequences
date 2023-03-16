#pragma once

#include "../../digest.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class Digest : public Crypto::Digest {
public:
    Data calc(Crypto::Digest::Algorithm algorithm, const Data& data) const override;
};

}
}
}

#pragma once

#include "../../digest.h"
#include "definitions.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

/// Вычисление хэш-функции с использованием КриптоПРО CSP
class Digest : public Crypto::Digest {
public:
    struct Opts {
        MutexNNPtr mutex;
    };

    Digest(Opts&& opts);

    Data calc(const ContextPtr& ctx, Crypto::Digest::Algorithm algorithm, const Data& data) const override;

private:
    Opts opts;
};

}
}
}

#pragma once

#include <QByteArray>
#include <memory>

namespace Crypto {

class Signer {
    virtual QByteArray sign(const QByteArray& data) = 0;
};
using SignerPtr = std::shared_ptr<Signer>;

class Provider {
    virtual SignerPtr getSigner() = 0;
};

}

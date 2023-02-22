#pragma once

#include "../definitions.h"

namespace Crypto {
namespace OpenSSL {

class Signer : public Crypto::Signer {
private:
    QByteArray sign(const QByteArray& data);
};

}
}

#pragma once

#include <memory>

#include "../definitions.h"

namespace Crypto {
namespace OpenSSL {

class Provider : public Crypto::Provider {
private:
    Provider();

    SignerPtr getSigner() override;

private:
    SignerPtr signer;
};

}
}

#include "provider.h"

#include "signer.h"

namespace Crypto {
namespace OpenSSL {

Provider::Provider()
    : signer(new Signer)
{
}

Crypto::SignerPtr Provider::getSigner()
{
    return signer;
}

}
}

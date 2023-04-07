#include "provider.h"

#include <lib/core/exception.h>

namespace Crypto {
namespace OpenSSL {

Provider::Provider(const Core::Config& config) { }

DigestPtr Provider::getDigest() const { throw Core::TODOException("<c46f1601>"); }

SignerPtr Provider::getSigner() const { throw Core::TODOException("<e7914515>"); }

CMSSignerPtr Provider::getCMSSigner() const { throw Core::TODOException("<db5ca83b>"); }

CertInfoFetcherPtr Provider::getCertInfoFetcher() const { throw Core::TODOException("<9b1eba1a>"); }

}
}

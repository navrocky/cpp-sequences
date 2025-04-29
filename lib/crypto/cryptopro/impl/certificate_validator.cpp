#include "certificate_validator.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

CertificateValidator::CertificateValidator(Validators&& validators)
    : validators(std::move(validators))
{
}

void CertificateValidator::validate(PCCERT_CONTEXT ctx) const
{
    for (const auto& validator : validators) {
        validator(ctx);
    }
}

}
}
}

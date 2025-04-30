#pragma once

#include <functional>

#include <cpcsp/CSP_WinCrypt.h>

namespace Crypto {
namespace CryptoPro {
namespace Impl {

/// Настраиваемая валидация сертификата перед его использованием (подпись, проверка подписи и т.д.)
class CertificateValidator {
public:
    using Validator = std::function<void(PCCERT_CONTEXT)>;
    using Validators = std::vector<Validator>;

    /// @param validators - список функций валидации
    CertificateValidator(Validators&& validators);

    /// Валидация сертификата
    void validate(PCCERT_CONTEXT ctx) const;

private:
    Validators validators;
};

}
}
}

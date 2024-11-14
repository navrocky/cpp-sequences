#pragma once

#include <lib/core/definitions.h>

#include "definitions.h"

namespace Crypto {

struct SignOpts {
    bool reverseSignature = true;
};

struct SignHashOpts {
    bool reverseSignature = true;
};

struct VerifyOpts {
    bool reverseSignature = true;
};

/// RAW подпись
class Signer {
public:
    virtual ~Signer() { }
    /// @brief Подписать данные
    /// @param data данные для подписи
    /// @param certAlias имя сертификата
    /// @return данные подписи
    virtual Data sign(
        const ContextPtr& ctx, const Data& data, const QString& certAlias, const SignOpts& signOpts = SignOpts()) const
        = 0;

    /// @brief Подписать хэш
    /// @param hashData хэш для подписи
    /// @param certAlias имя сертификата
    /// @return данные подписи
    virtual Data signHash(const ContextPtr& ctx, const Data& hashData, const QString& certAlias,
        const SignHashOpts& opts = SignHashOpts()) const
        = 0;

    /// @brief Проверить подпись данных
    /// @param data данные
    /// @param signature подпись
    /// @param certAlias имя сертификата
    /// @return true, если подпись верная
    virtual bool verify(const ContextPtr& ctx, const Data& data, const Data& signature, const QString& certAlias,
        const VerifyOpts& opts = {}) const
        = 0;

    /// @brief Проверить подпись данных переданным сертификатом
    /// @param data данные
    /// @param signature подпись
    /// @param cert тело сертификата
    /// @return true, если подпись верная
    virtual bool verify(const ContextPtr& ctx, const Data& data, const Data& signature, const Data& cert,
        const VerifyOpts& opts = {}) const
        = 0;

    /// @brief Проверить подпись ХЭШ
    /// @param data данные
    /// @param signature подпись
    /// @param certAlias имя сертификата
    /// @return true, если подпись верная
    virtual bool verifyHash(const ContextPtr& ctx, const Data& hash, const Data& signature, const QString& certAlias,
        const VerifyOpts& verifyOpts = {}) const
        = 0;
};

}

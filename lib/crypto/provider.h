#pragma once

#include "definitions.h"

namespace Crypto {

/// Крипто-провайдер
class Provider {
public:
    virtual ~Provider() { }
    /// @brief Получение класса, отвечающего за вычисление хэш-суммы
    virtual DigestPtr getDigest() const = 0;

    /// @brief Получение класса, отвечающего за вычисление RAW подписи
    virtual SignerPtr getSigner() const = 0;

    /// @brief Получение класса, отвечающего за вычисление CMS подписи
    virtual CMSSignerPtr getCMSSigner() const = 0;

    /// @brief Получение класса, отвечающего за получение информации о сертификате
    virtual CertInfoFetcherPtr getCertInfoFetcher() const = 0;
};

}

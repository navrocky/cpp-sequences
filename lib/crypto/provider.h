#pragma once

#include "definitions.h"

namespace Crypto {

/// Крипто-провайдер
class Provider {
public:
    /// @brief Получение класса, отвечающего за вычисление хэш-суммы
    virtual DigestPtr getDigest() const = 0;

    /// @brief Получение класса, отвечающего за вычисление RAW подписи
    virtual SignerPtr getSigner() const = 0;
};

}

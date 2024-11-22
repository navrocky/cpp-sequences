#pragma once

#include <lib/core/definitions.h>

#include "definitions.h"

namespace Crypto {

/// CMS подпись
class CMSSigner {
public:
    virtual ~CMSSigner() { }
    /// @brief Подписать данные
    /// @param data данные для подписи
    /// @param keyName имя, псевдоним или ID ключевого контейнера
    /// @return данные подписи
    virtual Data sign(const ContextPtr& ctx, const Data& data, const QString& keyName) const = 0;

    /// @brief Проверить подпись данных
    /// @param data данные
    /// @param signature подпись
    /// @param keyName имя, псевдоним или ID ключевого контейнера
    /// @return true, если подпись верная
    virtual bool verify(const ContextPtr& ctx, const Data& data, const Data& signature, const QString& keyName) const
        = 0;
};

}

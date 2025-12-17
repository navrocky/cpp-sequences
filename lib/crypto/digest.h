#pragma once

#include <QString>

#include <lib/core/definitions.h>

#include "definitions.h"

namespace Crypto {

/// Вычисление хэш-функции
class Digest {
public:
    virtual ~Digest() { }

    /// Поддерживаемые алгоритмы хэширования
    enum class Algorithm {
        /// ГОСТ 34.11-2012. Используется при формировании хэша клиентского сертификата для авторизации V2 и при
        /// формировании xmldsig подписи СМЭВ 3 конверта в случае работы с ключами ГОСТ 2012 и длиной ключа в 256.
        GOST_3411_2012_256,

        /// ГОСТ 34.11-2012 512. Может использоваться при формировании xmldsig подписи СМЭВ 3 конверта при работе с
        /// ключами ГОСТ 2012 с длиной ключа 512 (маловероятно т.к. почти у всех ключи с 256).
        GOST_3411_2012_512,

        // SHA-1
        SHA1,
    };

    static Algorithm stringToAlgorithm(const QString&);
    static QString algorithmToString(Algorithm);

    /// @brief Вычисление хэш от данных по указанному алгоритму
    /// @param algorithm алгоритм хэширования
    /// @param data данные для хэширования
    /// @return хэш данных
    virtual Data calc(const ContextPtr& ctx, Algorithm algorithm, const Data& data) const = 0;
};

}

#pragma once

#include "definitions.h"

namespace Crypto {

/// Различная информация о сертификате
class CertInfoFetcher {
public:
    /// @brief Получить тело сертификата
    /// @param certAlias имя сертификата
    /// @return тело сертификата
    virtual QByteArray getBody(const QString& certAlias) const = 0;
};

}

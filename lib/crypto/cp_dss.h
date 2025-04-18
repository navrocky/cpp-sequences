#pragma once

#include <lib/core/definitions.h>
#include <lib/core/promise.h>

#include <QByteArray>

namespace Crypto {

/// Специфичные функции для обеспечения работы эмуляции КриптоПро DSS
class CpDss {
public:
    virtual ~CpDss() { }

    /// Генерация ключа согласования (Agree Key)
    virtual Promise<QByteArray> generateAgreeKey(const ContextPtr& ctx, const QString& keyName, const QByteArray& mask,
        const QByteArray& publicKeyInfo, const QByteArray& ukm)
        = 0;
};

}

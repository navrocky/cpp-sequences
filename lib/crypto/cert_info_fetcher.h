#pragma once

#include <QDateTime>
#include <QString>

#include <lib/core/definitions.h>

namespace Crypto {

/// Различная информация о сертификате
class CertInfoFetcher {
public:
    struct Info {
        QString signatureAlgOid;
        QDateTime notBefore;
        QDateTime notAfter;
        QString subject;
        QString issuer;
        QByteArray serial;
        QByteArray body;

        bool operator==(const Info& other) const;
    };

    virtual ~CertInfoFetcher() { }

    /// @brief Получить информацию о сертификате
    virtual Info get(const ContextPtr& ctx, const QString& certAlias) const = 0;
};

}

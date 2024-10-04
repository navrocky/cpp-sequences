#pragma once

#include <QDateTime>
#include <QString>

#include <lib/core/definitions.h>

namespace Crypto {

struct X500NamePart {
    QString oid;
    QString name;
    QString value;
};
using X500Name = std::vector<X500NamePart>;

/// Различная информация о сертификате
class CertInfoFetcher {
public:

    struct Info {
        QString signatureAlgOid;
        QDateTime notBefore;
        QDateTime notAfter;
        QString subject;
        X500Name subjectName;
        QString issuer;
        X500Name issuerName;
        QByteArray serial;
        QByteArray body;
        bool hasPin = false;

        bool operator==(const Info& other) const;
    };

    virtual ~CertInfoFetcher() { }

    /// @brief Получить информацию о сертификате
    virtual Info get(const ContextPtr& ctx, const QString& certAlias) const = 0;
};

}

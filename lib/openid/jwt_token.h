#pragma once

#include <QDateTime>
#include <QString>
#include <QVariantMap>

namespace OpenId {

class JwtToken {
public:
    static JwtToken fromString(const QString& token);

    const QVariantMap& getHeader() const { return header; }
    const QVariantMap& getPayload() const { return payload; }
    const QByteArray& getSignature() const { return signature; }

    QString getSubject() const;
    QDateTime getIssuedAt() const;
    QDateTime getExpiresAt() const;

private:
    QVariantMap header;
    QVariantMap payload;
    QByteArray signature;
};

}

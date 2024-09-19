#pragma once

#include <memory>

#include <QDateTime>
#include <QString>
#include <QVariantMap>

namespace OpenId {

class JwtToken;
using JwtTokenPtr = std::shared_ptr<JwtToken>;

class JwtToken {
public:
    static JwtTokenPtr fromString(const QString& token);

    const QVariantMap& getHeaderMap() const { return headerMap; }
    const QVariantMap& getPayloadMap() const { return payloadMap; }
    const QByteArray& getSignature() const { return signature; }
    QByteArray getHeaderBase64Url() const { return headerBase64Url; }
    QByteArray getPayloadBase64Url() const { return payloadBase64Url; }

private:
    QByteArray headerBase64Url;
    QVariantMap headerMap;
    QByteArray payloadBase64Url;
    QVariantMap payloadMap;
    QByteArray signature;
};

struct JwtTokenHeader {
    // Signature algorithm
    QString alg;
    // Key type
    QString typ;
    // Key ID in key storage
    QString kid;

    static JwtTokenHeader fromVariant(const QVariant& v);
};

struct JwtTokenPayload {
    // Subject (ID of user)
    QString subject;
    // Expired at
    QDateTime expiredAt;
    // Issued at
    QDateTime issuedAt;

    static JwtTokenPayload fromVariant(const QVariant& v);
};

}

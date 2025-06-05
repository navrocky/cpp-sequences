#pragma once

#include <QDateTime>
#include <QString>
#include <QVariantMap>

#include "definitions.h"

namespace OpenId {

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
    QString email;
    QString name;
    QString givenName;
    QString familyName;
    QString preferredUsername;

    // Expired at
    QDateTime expiredAt;
    // Issued at
    QDateTime issuedAt;

    using ClientId = QString;
    struct ResourceAccess;
    std::map<ClientId, ResourceAccess> resourceAccess;

    // Groups of user
    std::vector<QString> groups;

    static JwtTokenPayload fromVariant(const QVariant& v);

    struct ResourceAccess {
        std::vector<QString> roles;
        static ResourceAccess fromVariant(const QVariant& v);
    };
};

class JwtToken {
public:
    static JwtTokenNNPtr fromString(const QString& token);

    const QVariantMap& getHeaderMap() const { return headerMap; }
    const QVariantMap& getPayloadMap() const { return payloadMap; }
    const QByteArray& getSignature() const { return signature; }
    QByteArray getHeaderBase64Url() const { return headerBase64Url; }
    QByteArray getPayloadBase64Url() const { return payloadBase64Url; }

    JwtTokenPayload getPayload() const;

private:
    QByteArray headerBase64Url;
    QVariantMap headerMap;
    QByteArray payloadBase64Url;
    QVariantMap payloadMap;
    QByteArray signature;
};

}

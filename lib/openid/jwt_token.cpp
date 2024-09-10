#include "jwt_token.h"

#include <QJsonDocument>

#include <lib/core/exception.h>

namespace OpenId {

namespace {
QVariantMap parseJsonObject(const QByteArray& json)
{
    QJsonParseError error;
    auto doc = QJsonDocument::fromJson(json, &error);
    if (error.error != QJsonParseError::NoError)
        throw Core::IllegalArgumentException(QString("<25904e25> Invalid JSON: %1").arg(error.errorString()));
    auto v = doc.toVariant();
    if (v.type() != QVariant::Map)
        throw Core::IllegalArgumentException("<30f02b26> Invalid JSON type");
    return v.toMap();
}

}

JwtToken JwtToken::fromString(const QString& token)
{
    auto parts = token.split(".");
    if (parts.size() != 3)
        throw Core::IllegalArgumentException("<a6c87414> Invalid JWT token format");

    auto headerBase64 = parts[0];
    auto payloadBase64 = parts[1];
    auto signatureBase64Url = parts[2];

    auto header = QByteArray::fromBase64(
        headerBase64.toUtf8(), QByteArray::AbortOnBase64DecodingErrors | QByteArray::Base64UrlEncoding);
    if (header.isEmpty())
        throw Core::IllegalArgumentException("<976a0f02> Invalid header encoding");
    auto payload = QByteArray::fromBase64(
        payloadBase64.toUtf8(), QByteArray::AbortOnBase64DecodingErrors | QByteArray::Base64UrlEncoding);
    if (payload.isEmpty())
        throw Core::IllegalArgumentException("<79d7d8ac> Invalid payload encoding");
    auto signature = QByteArray::fromBase64(
        signatureBase64Url.toUtf8(), QByteArray::AbortOnBase64DecodingErrors | QByteArray::Base64UrlEncoding);
    if (signature.isEmpty())
        throw Core::IllegalArgumentException("<d892104f> Invalid signature encoding");

    JwtToken result;

    result.header = parseJsonObject(header);
    result.payload = parseJsonObject(payload);
    result.signature = signature;

    return result;
}

QString JwtToken::getSubject() const { return payload["sub"].toString(); }

QDateTime JwtToken::getIssuedAt() const
{
    QDateTime dt;
    dt.setTime_t(payload["iat"].toInt());
    return dt;
}

QDateTime JwtToken::getExpiresAt() const
{
    QDateTime dt;
    dt.setTime_t(payload["exp"].toInt());
    return dt;
}

}

#include "jwt_token.h"

#include <QJsonDocument>

#include <lib/core/exception.h>
#include <lib/core/qvariant_walker.h>

using namespace Core;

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

QDateTime dateTimeFromTS(uint32_t ts)
{
    QDateTime dt;
    dt.setTime_t(ts);
    return dt;
}

}

JwtTokenPtr JwtToken::fromString(const QString& token)
{
    auto parts = token.split(".");
    if (parts.size() != 3)
        throw Core::IllegalArgumentException("<a6c87414> Invalid JWT token format");

    auto headerBase64 = parts[0].toUtf8();
    auto payloadBase64 = parts[1].toUtf8();
    auto signatureBase64 = parts[2].toUtf8();

    auto header
        = QByteArray::fromBase64(headerBase64, QByteArray::AbortOnBase64DecodingErrors | QByteArray::Base64UrlEncoding);
    if (header.isEmpty())
        throw Core::IllegalArgumentException("<976a0f02> Invalid header encoding");
    auto payload = QByteArray::fromBase64(
        payloadBase64, QByteArray::AbortOnBase64DecodingErrors | QByteArray::Base64UrlEncoding);
    if (payload.isEmpty())
        throw Core::IllegalArgumentException("<79d7d8ac> Invalid payload encoding");
    auto signature = QByteArray::fromBase64(
        signatureBase64, QByteArray::AbortOnBase64DecodingErrors | QByteArray::Base64UrlEncoding);
    if (signature.isEmpty())
        throw Core::IllegalArgumentException("<d892104f> Invalid signature encoding");

    auto result = std::make_shared<JwtToken>();

    result->headerMap = parseJsonObject(header);
    result->headerBase64Url = headerBase64;
    result->payloadMap = parseJsonObject(payload);
    result->payloadBase64Url = payloadBase64;
    result->signature = signature;

    return result;
}

JwtTokenHeader JwtTokenHeader::fromVariant(const QVariant& v)
{
    QVariantWalker w(v);
    return JwtTokenHeader {
        .alg = w["alg"].asString(),
        .typ = w["typ"].asString(),
        .kid = w["kid"].asString(),
    };
}

JwtTokenPayload JwtTokenPayload::fromVariant(const QVariant& v)
{
    QVariantWalker w(v);
    return JwtTokenPayload {
        .subject = w["sub"].asString(),
        .expiredAt = dateTimeFromTS(w["exp"].asUInt32()),
        .issuedAt = dateTimeFromTS(w["iat"].asUInt32()),
    };
}
}

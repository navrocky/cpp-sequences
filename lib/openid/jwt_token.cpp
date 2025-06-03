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
    dt.setTimeSpec(Qt::UTC);
    dt.setTime_t(ts);
    return dt;
}

}

JwtTokenNNPtr JwtToken::fromString(const QString& token)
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

    auto result = makeNNShared<JwtToken>();

    result->headerMap = parseJsonObject(header);
    result->headerBase64Url = headerBase64;
    result->payloadMap = parseJsonObject(payload);
    result->payloadBase64Url = payloadBase64;
    result->signature = signature;

    return result;
}

JwtTokenPayload JwtToken::getPayload() const { return JwtTokenPayload::fromVariant(payloadMap); }

JwtTokenHeader JwtTokenHeader::fromVariant(const QVariant& v)
{
    QVariantWalker w(v);
    return JwtTokenHeader {
        .alg = w["alg"].required<QString>(),
        .typ = w["typ"].required<QString>(),
        .kid = w["kid"].required<QString>(),
    };
}

JwtTokenPayload JwtTokenPayload::fromVariant(const QVariant& v)
{
    QVariantWalker w(v);
    return JwtTokenPayload {
        .subject = w["sub"].required<QString>(),
        .email = w["email"].optional(QString()),
        .name = w["name"].optional(QString()),
        .givenName = w["given_name"].optional(QString()),
        .familyName = w["family_name"].optional(QString()),
        .preferredUsername = w["preferred_username"].optional(QString()),
        .expiredAt = dateTimeFromTS(w["exp"].required<uint32_t>()),
        .issuedAt = dateTimeFromTS(w["iat"].required<uint32_t>()),
        .resourceAccess = w["resource_access"].mapObj([](const QVariantWalker& w) {
            auto m = w.asMap();
            std::map<ClientId, ResourceAccess> res;
            for (auto it = m.begin(); it != m.end(); ++it) {
                res[it.key()] = ResourceAccess::fromVariant(it.value());
            }
            return res;
        }),
        .groups = w["groups"].mapOptionalList([](const QVariantWalker& w) { return w.required<QString>(); }),
    };
}

JwtTokenPayload::ResourceAccess JwtTokenPayload::ResourceAccess::fromVariant(const QVariant& v)
{
    QVariantWalker w(v);
    return ResourceAccess {
        .roles = w["roles"].mapList([](const QVariantWalker& w) { return w.required<QString>(); }),
    };
}
}

#include "jwt_token_validator.h"

#include <lib/core/class_logger.h>
#include <lib/core/exception.h>
#include <lib/crypto/provider.h>
#include <lib/crypto/signer.h>

namespace OpenId {

// CLASS_LOGGER(OpenId::JwtTokenValidator)

using namespace std;

JwtTokenValidator::JwtTokenValidator(const Opts& opts)
    : opts(opts)
{
}

QtPromise::QPromise<Result<>> JwtTokenValidator::validate(const ContextPtr& ctx, const JwtTokenPtr& token)
{
    Keys keysCopy;
    {
        unique_lock<mutex> l(keysMutex);
        if (keys.has_value()) {
            keysCopy = *keys;
        } else {
            return opts.client->getConfiguration().then([this, token, ctx](const Configuration& conf) {
                return opts.client->getKeys(conf).then([this, token, ctx](const Keys& keys) {
                    {
                        unique_lock<mutex> l(keysMutex);
                        this->keys = keys;
                    }
                    return QtPromise::resolve(validateImpl(ctx, keys, token));
                });
            });
        }
    }
    return QtPromise::resolve(validateImpl(ctx, keysCopy, token));
}

Result<> JwtTokenValidator::validateImpl(const ContextPtr& ctx, const Keys& keys, const JwtTokenPtr& token)
{
    auto now = QDateTime::currentDateTimeUtc();

    auto jwtPayload = JwtTokenPayload::fromVariant(token->getPayloadMap());

    if (now < jwtPayload.issuedAt)
        return Core::InternalErrorException("<958c8872> Token issued in the feature");
    if (now > jwtPayload.expiredAt)
        return Core::InternalErrorException("<4ed81087> Token expired");

    auto header = JwtTokenHeader::fromVariant(token->getHeaderMap());
    auto kid = header.kid;

    auto it = std::find_if(keys.begin(), keys.end(), [&kid](const Key& k) { return k.kid == kid; });
    if (it == keys.end())
        return Core::InternalErrorException(QString("<b9091aca> Key not found (kid=%1)").arg(kid));

    auto key = *it;
    if (key.x5c.empty())
        return Core::InternalErrorException(QString("<b9091aca> Key not contains certificate (kid=%1)").arg(kid));
    auto cert = QByteArray::fromBase64(key.x5c[0].toUtf8(), QByteArray::AbortOnBase64DecodingErrors);
    if (cert.isEmpty())
        return Core::InternalErrorException(QString("<9ca74725> Invalid certificate encoding (kid=%1)").arg(kid));

    auto signer = opts.cryptoProvider->getSigner();

    auto data = token->getHeaderBase64Url() + "." + token->getPayloadBase64Url();
    auto isOk = signer->verify(ctx, data, token->getSignature(), cert);

    return isOk ? Result<>(Success()) : Core::InternalErrorException("<9ca74725> Invalid signature");
}
}

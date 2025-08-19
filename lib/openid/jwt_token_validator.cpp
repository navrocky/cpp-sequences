#include "jwt_token_validator.h"

#include <lib/core/class_logger.h>
#include <lib/core/exception.h>
#include <lib/crypto/provider.h>
#include <lib/crypto/signer.h>

#include "configuration_service.h"
#include "jwt_token.h"

namespace OpenId {

CLASS_LOGGER(OpenId::JwtTokenValidator)

using namespace std;

namespace {

Result<> validateImpl(
    const ContextPtr& ctx, const Crypto::ProviderNNPtr& cryptoProvider, const Keys& keys, const JwtTokenNNPtr& token)
{
    auto now = QDateTime::currentDateTimeUtc();

    auto jwtPayload = JwtTokenPayload::fromVariant(token->getPayloadMap());

    if (now < jwtPayload.issuedAt)
        return Core::InternalErrorException("<958c8872> Token issued in the feature");
    if (now > jwtPayload.expiredAt)
        return Core::InternalErrorException("<4ed81087> Token expired");

    auto header = JwtTokenHeader::fromVariant(token->getHeaderMap());
    auto kid = header.kid;

    auto it = std::find_if(keys.begin(), keys.end(), [&kid](const KeyNNPtr& k) { return k->kid == kid; });
    if (it == keys.end())
        return Core::InternalErrorException(QString("<b9091aca> Key not found (kid=%1)").arg(kid));

    auto key = *it;
    if (key->x5c.empty())
        return Core::InternalErrorException(QString("<424316ac> Key not contains certificate (kid=%1)").arg(kid));
    auto cert = QByteArray::fromBase64(key->x5c[0].toUtf8(), QByteArray::AbortOnBase64DecodingErrors);
    if (cert.isEmpty())
        return Core::InternalErrorException(QString("<9ca74725> Invalid certificate encoding (kid=%1)").arg(kid));

    auto signer = cryptoProvider->getSigner();

    auto data = token->getHeaderBase64Url() + "." + token->getPayloadBase64Url();
    auto isOk = signer->verify(ctx, data, token->getSignature(), cert);

    return isOk ? Result<>(Success()) : Core::InternalErrorException("<366e0191> Invalid signature");
}

}

JwtTokenValidator::JwtTokenValidator(const Opts& opts)
    : opts(opts)
{
}

Promise<Result<>> JwtTokenValidator::validate(const ContextPtr& ctx, const JwtTokenNNPtr& token)
{
    auto cp = opts.cryptoProvider;
    auto confService = opts.configurationService;

    auto validateBlock = [confService, ctx, token, cp] {
        return confService->getKeys(ctx).then(
            [ctx, token, cp](const Keys& keys) { return QtPromise::resolve(validateImpl(ctx, cp, keys, token)); });
    };

    // Пытаемся первый раз провалидировать токен, если валидация не проходит, то сбрасываем OpenId конфигурацию и
    // пытаемся провалидировать ещё раз
    return validateBlock().then([confService, validateBlock](const Result<>& res) {
        if (res.isSucceess())
            return QtPromise::resolve(res);
        qCWarning(log) << "<0b48f4eb> Cannot validate JWT. Retry with fresh OpenId configuration. Error: "
                       << res.error().what();
        confService->resetCache();
        return validateBlock();
    });
}

}

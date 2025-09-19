#include "oauth2_middleware.h"

#include <lib/3rdparty/http-server/httpRequest.h>
#include <lib/core/std_tools.h>
#include <lib/openid/jwt_token.h>
#include <lib/openid/jwt_token_validator.h>

#include "../http/tools.h"

Q_GLOBAL_STATIC_WITH_ARGS(
    QRegularExpression, BEARER_AUTH_RX, ("^Bearer (.+)$", QRegularExpression::PatternOption::CaseInsensitiveOption));

OAuth2Middleware::OAuth2Middleware(Opts&& opts)
    : opts(std::move(opts))
{
}

HttpPromise OAuth2Middleware::process(HttpDataPtr data)
{
    auto ctx = HTTP::getCtx(data);

    QString auth;
    if (!data->request->header("Authorization", &auth))
        return HttpPromise::resolve(data);

    auto bearerToken = parseBearerAuthHeaderValue(auth);
    if (bearerToken.isEmpty())
        return HttpPromise::resolve(data);

    try {
        auto token = OpenId::JwtToken::fromString(bearerToken);
        auto clientId = opts.clientId;

        return opts.jwtValidator->validate(ctx, token).then([data, ctx, token, clientId](Result<> result) {
            if (!result.isSucceess())
                throw Core::ForbiddenException("<ac43f92c> Invalid authorization data");

            auto payload = token->getPayload();

            auto it = payload.resourceAccess.find(clientId);
            if (it == payload.resourceAccess.end()) {
                // Если пришел маркер доступа от выданный для другого клиента, берем его роли
                it = payload.resourceAccess.begin();
            }

            std::set<QString> roles;
            if (it != payload.resourceAccess.end()) {
                roles = it->second.roles >> toSet();
            }

            ctx->userInfo = User {
                .id = payload.subject,
                .login = payload.preferredUsername,
                .email = payload.email,
                .groups = payload.groups >> toSet(),
                .roles = roles,
            };

            return HttpPromise::resolve(data);
        });

    } catch (const std::exception& e) {
        std::throw_with_nested(Core::ForbiddenException("<0be0c226> Invalid JWT token"));
    }
}

QString OAuth2Middleware::parseBearerAuthHeaderValue(const QString& headerValue)
{
    auto m = BEARER_AUTH_RX->match(headerValue);
    if (!m.hasMatch())
        return QString();
    return m.captured(1).trimmed();
}

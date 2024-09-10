#include "oauth2_middleware.h"

#include <lib/3rdparty/http-server/httpRequest.h>
#include <lib/openid/jwt_token.h>

#include "../http/tools.h"

Q_GLOBAL_STATIC_WITH_ARGS(
    QRegularExpression, BEARER_AUTH_RX, ("^Bearer (.+)$", QRegularExpression::PatternOption::CaseInsensitiveOption));

OAuth2Middleware::OAuth2Middleware() { }

HttpPromise OAuth2Middleware::process(HttpDataPtr data)
{
    auto ctx = HTTP::getCtx(data);

    QString auth;
    if (!data->request->header("Authorization", &auth))
        return HttpPromise::resolve(data);

    auto bearerToken = parseBearerAuthHeaderValue(auth);
    if (bearerToken.isEmpty())
        return HttpPromise::resolve(data);

    auto token = OpenId::JwtToken::fromString(bearerToken);


    // auto user = usersRepository->findByLogin(basicAuth->username);
    // if (!user || Auth::calcPasswordSha256(basicAuth->password) != user->passwordSha256)
    //     throw Core::Exception(Core::StdError::Forbidden, "<56441814> Invalid username or password");

    // ctx->userInfo = user;

    return HttpPromise::resolve(data);
}

QString OAuth2Middleware::parseBearerAuthHeaderValue(const QString& headerValue)
{
    auto m = BEARER_AUTH_RX->match(headerValue);
    if (!m.hasMatch())
        return QString();
    return m.captured(1).trimmed();
}

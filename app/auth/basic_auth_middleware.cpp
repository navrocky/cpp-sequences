#include "basic_auth_middleware.h"

#include <QRegularExpression>

#include <lib/3rdparty/http-server/httpRequest.h>
#include <lib/auth/users.h>
#include <lib/core/context.h>
#include <lib/core/exception.h>

#include "../http/tools.h"

Q_GLOBAL_STATIC_WITH_ARGS(
    QRegularExpression, basicAuthRx, ("^Basic (.+)$", QRegularExpression::PatternOption::CaseInsensitiveOption));

BasicAuthMiddleware::BasicAuthMiddleware(const Auth::UsersRepositoryPtr& usersRepository)
    : usersRepository(usersRepository)
{
}

HttpPromise BasicAuthMiddleware::process(HttpDataPtr data)
{
    auto ctx = HTTP::getCtx(data);

    QString auth;
    if (!data->request->header("Authorization", &auth))
        return HttpPromise::resolve(data);

    auto basicAuth = parseBasicAuthHeaderValue(auth);
    if (!basicAuth)
        return HttpPromise::resolve(data);

    auto user = usersRepository->findByLogin(basicAuth->username);
    if (!user || Auth::calcPasswordSha256(basicAuth->password) != user->passwordSha256)
        throw Core::Exception(Core::StdError::Forbidden, "<56441814> Invalid username or password");

    ctx->userInfo = user;

    return HttpPromise::resolve(data);
}

nonstd::optional<BasicAuthMiddleware::BasicAuth> BasicAuthMiddleware::parseBasicAuthHeaderValue(
    const QString& headerValue)
{
    auto m = basicAuthRx->match(headerValue);
    if (!m.hasMatch())
        return nonstd::nullopt;
    auto pair = QString::fromUtf8(QByteArray::fromBase64(m.captured(1).toUtf8())).split(":");
    if (pair.size() != 2)
        throw Core::Exception(Core::StdError::IllegalArgument, "<52b712c4> Invalid basic auth value");
    return BasicAuth {
        .username = pair[0].trimmed(),
        .password = pair[1].trimmed(),
    };
}

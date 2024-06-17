#pragma once

#include <set>

#include <http/middleware.h>

#include <lib/auth/definitions.h>
#include <lib/core/optional.hpp>

struct BasicAuthUser {
    QString login;
    QString password;
    QString passwordSha256;
    std::set<QString> roles;
};

class BasicAuthMiddleware : public HTTP::Middleware {
public:
    BasicAuthMiddleware(const Auth::UsersRepositoryPtr& usersRepository);

    HttpPromise process(HttpDataPtr data) override;

private:
    struct BasicAuth {
        QString username;
        QString password;
    };

    nonstd::optional<BasicAuth> parseBasicAuthHeaderValue(const QString& headerValue);

    Auth::UsersRepositoryPtr usersRepository;
};

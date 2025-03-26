#pragma once

#include <http/middleware.h>
#include <lib/core/not_null.h>
#include <lib/openid/definitions.h>

class OAuth2Middleware : public HTTP::Middleware {

public:
    struct Opts {
        OpenId::JwtTokenValidatorNNPtr jwtValidator;
        QString clientId;
    };

    OAuth2Middleware(Opts&& opts);

    HttpPromise process(HttpDataPtr data) override;

private:
    QString parseBearerAuthHeaderValue(const QString& headerValue);

    Opts opts;
};

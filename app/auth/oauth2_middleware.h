#pragma once

#include <http/middleware.h>

class OAuth2Middleware : public HTTP::Middleware {

public:
    OAuth2Middleware();

    HttpPromise process(HttpDataPtr data) override;


private:
    QString parseBearerAuthHeaderValue(const QString& headerValue);
};


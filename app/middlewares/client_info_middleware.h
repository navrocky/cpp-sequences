#pragma once

#include <http/middleware.h>
#include <lib/auth/definitions.h>

class ClientInfoMiddleware : public HTTP::Middleware {
public:
    HttpPromise process(HttpDataPtr data) override;
};

#pragma once

#include <http/middleware.h>

class CheckProtectedMiddleware : public HTTP::Middleware {
public:
    HttpPromise process(HttpDataPtr data) override;
};

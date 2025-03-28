#pragma once

#include <http/middleware.h>
#include <lib/auth/definitions.h>

class AuditMiddleware : public HTTP::Middleware {
public:
    struct Opts {
        Auth::PermissionsServiceNNPtr permissionsService;
    };
    AuditMiddleware(Opts&& opts);
    HttpPromise process(HttpDataPtr data) override;

private:
    Opts opts;
};

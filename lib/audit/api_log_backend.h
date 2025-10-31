#pragma once

#include <QNetworkAccessManager>

#include <lib/core/definitions.h>
#include <lib/core/sync_http_client.h>
#include <lib/db/definitions.h>

#include "log.h"

namespace Audit {

class ApiLogBackend : public LogBackend {
public:
    struct Opts {
        QString baseUrl;
        QString basicAuthLogin;
        QString basicAuthPassword;
        bool logRequests = false;
        bool logResponses = false;
    };

    ApiLogBackend(Opts&& opts);

    void logAction(const ContextPtr& ctx, const Action& action) override;

private:
    Opts opts_;
    Core::SyncHttpClient client;
};

}

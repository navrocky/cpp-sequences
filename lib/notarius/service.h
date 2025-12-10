#pragma once

#include <lib/app/services/definitions.h>
#include <lib/core/context.h>
#include <lib/crypto/definitions.h>
#include <lib/db/definitions.h>
#include <lib/key_containers/definitions.h>
#include <lib/two_factor/definitions.h>
#include <lib/audit/definitions.h>

namespace Notarius {

class Service {
public:
    struct Opts {
        Crypto::ProviderNNPtr cryptoProvider;
        Audit::LogNNPtr auditLog;
        TwoFactor::ServicePtr twoFactorService;
        KeyContainers::KeyContainersServiceNNPtr keyContainersService;
        App::Services::SignMetricsServiceNNPtr signMetricsService;
    };

    Service(Opts&& opts);

    QByteArray getCertificate(const ContextPtr& ctx, const QByteArray& request);
    QByteArray sign(const ContextPtr& ctx, const QByteArray& request);
    QByteArray verify(const ContextPtr& ctx, const QByteArray& request);

private:
    Opts opts;
};

}

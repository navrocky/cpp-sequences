#pragma once

#include <lib/app/services/definitions.h>
#include <lib/audit/definitions.h>
#include <lib/crypto/definitions.h>
#include <lib/key_containers/definitions.h>
#include <lib/telemetry/core/metrics/definitions.h>
#include <lib/two_factor/definitions.h>
#include <lib/xml/definitions.h>

#include <http/api_controller.h>

class ApiV1Controller : public HTTP::ApiController {
    Q_OBJECT
public:
    struct Opts {
        Crypto::ProviderNNPtr provider;
        XML::SignerNNPtr xmlSigner;
        Audit::LogNNPtr auditLog;
        TwoFactor::ServicePtr twoFactorService;
        KeyContainers::KeyContainersServiceNNPtr keyContainersService;
        App::Services::SignMetricsServiceNNPtr signMetricsService;
        Telemetry::Metrics::ProviderNNPtr metricsProvider;
    };

    ApiV1Controller(const HTTP::RequestHandlerPtr& requestHandler, Opts&& opts);

private:
    HttpPromise rawSign(HttpDataPtr data);
    HttpPromise smimeSign(HttpDataPtr data);
    HttpPromise rawSignVerify(HttpDataPtr data);
    HttpPromise calcCertDigest(HttpDataPtr data);
    HttpPromise xmlDSig(HttpDataPtr data);

    Opts opts;

    Telemetry::Metrics::CounterPtr<uint64_t> rawSignRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> smimeSignRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> rawSignVerifyRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> calcCertDigestRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> xmlDsigRequests;
};

#pragma once

#include <http/api_controller.h>
#include <lib/app/services/definitions.h>
#include <lib/audit/definitions.h>
#include <lib/crypto/definitions.h>
#include <lib/key_containers/definitions.h>
#include <lib/telemetry/core/metrics/definitions.h>
#include <lib/two_factor/definitions.h>
#include <lib/xml/definitions.h>

namespace ApiV3 {

class CryptoController : public HTTP::ApiController {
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

    CryptoController(const HTTP::RequestHandlerPtr& requestHandler, Opts&& opts);

private:
    HttpPromise calcDigest(HttpDataPtr data);
    HttpPromise rawSign(HttpDataPtr data);
    HttpPromise rawSignHash(HttpDataPtr data);
    HttpPromise rawSignVerify(HttpDataPtr data);
    HttpPromise rawSignHashVerify(HttpDataPtr data);
    HttpPromise cmsSign(HttpDataPtr data);
    HttpPromise cmsSignVerify(HttpDataPtr data);
    HttpPromise getCertInfo(HttpDataPtr data);
    HttpPromise xmlSign(HttpDataPtr data);
    HttpPromise xmlSignVerify(HttpDataPtr data);

    Opts opts;

    Telemetry::Metrics::CounterPtr<uint64_t> calcDigestRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> rawSignRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> rawSignVerifyRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> rawSignHashRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> rawSignHashVerifyRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> cmsSignRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> cmsSignVerifyRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> xmlSignRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> xmlSignVerifyRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> getCertRequests;
};

}

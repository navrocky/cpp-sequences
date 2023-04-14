#pragma once

#include <lib/crypto/definitions.h>
#include <lib/telemetry/core/metrics/definitions.h>

#include <common/api_controller.h>

class ApiV2Controller : public ApiController {
    Q_OBJECT
public:
    ApiV2Controller(
        const Crypto::ProviderPtr& provider, const RequestHandlerPtr& requestHandler, QObject* parent = nullptr);

private:
    HttpPromise calcDigest(HttpDataPtr data);
    HttpPromise rawSign(HttpDataPtr data);
    HttpPromise rawSignVerify(HttpDataPtr data);
    HttpPromise cmsSign(HttpDataPtr data);
    HttpPromise cmsSignVerify(HttpDataPtr data);
    HttpPromise getCert(HttpDataPtr data);

    Crypto::ProviderPtr provider;

    Telemetry::Metrics::CounterPtr<uint64_t> calcDigestRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> rawSignRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> rawSignVerifyRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> cmsSignRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> cmsSignVerifyRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> getCertRequests;
};

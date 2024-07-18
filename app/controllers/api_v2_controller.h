#pragma once

#include <lib/crypto/definitions.h>
#include <lib/telemetry/core/metrics/definitions.h>
#include <lib/xml/definitions.h>

#include <http/api_controller.h>

class ApiV2Controller : public HTTP::ApiController {
    Q_OBJECT
public:
    ApiV2Controller(const Crypto::ProviderPtr& provider, const HTTP::RequestHandlerPtr& requestHandler,
        const XML::SignerPtr& xmlSigner, QObject* parent = nullptr);

private:
    HttpPromise calcDigest(HttpDataPtr data);
    HttpPromise rawSign(HttpDataPtr data);
    HttpPromise rawSignVerify(HttpDataPtr data);
    HttpPromise cmsSign(HttpDataPtr data);
    HttpPromise cmsSignVerify(HttpDataPtr data);
    HttpPromise getCertInfo(HttpDataPtr data);
    HttpPromise xmlSign(HttpDataPtr data);
    HttpPromise xmlSignVerify(HttpDataPtr data);

    Crypto::ProviderPtr provider;
    XML::SignerPtr xmlSigner;

    Telemetry::Metrics::CounterPtr<uint64_t> calcDigestRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> rawSignRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> rawSignVerifyRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> cmsSignRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> cmsSignVerifyRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> xmlSignRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> xmlSignVerifyRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> getCertRequests;
};

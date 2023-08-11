#pragma once

#include <lib/crypto/definitions.h>
#include <lib/telemetry/core/metrics/definitions.h>
#include <lib/xml/definitions.h>

#include <common/api_controller.h>

class ApiV1Controller : public ApiController {
    Q_OBJECT
public:
    ApiV1Controller(const Crypto::ProviderPtr& provider, const RequestHandlerPtr& requestHandler,
        const XML::SignerPtr& xmlSigner, QObject* parent = nullptr);

    QString requireStrParameter(const HttpDataPtr& data, const QString& name) const;
    QByteArray requireDataParameter(const HttpDataPtr& data, const QString& name) const;

private:
    HttpPromise rawSign(HttpDataPtr data);
    HttpPromise smimeSign(HttpDataPtr data);
    HttpPromise rawSignVerify(HttpDataPtr data);
    HttpPromise calcCertDigest(HttpDataPtr data);
    HttpPromise xmlDSig(HttpDataPtr data);

    Crypto::ProviderPtr provider;
    XML::SignerPtr xmlSigner;

    Telemetry::Metrics::CounterPtr<uint64_t> rawSignRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> smimeSignRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> rawSignVerifyRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> calcCertDigestRequests;
    Telemetry::Metrics::CounterPtr<uint64_t> xmlDsigRequests;
};

#pragma once

#include <lib/telemetry/core/metrics/definitions.h>

#include "../provider.h"

class QNetworkAccessManager;

namespace Crypto {
namespace CryptoPro {
namespace Impl {
class LicenseMetricsService;
}

/// Крипто-провайдер, использующий библиотеку КриптоПРО CSP 5
class Provider : public Crypto::Provider {
public:
    struct Opts {
        NotNullPtr<QNetworkAccessManager> networkAccessManager;
        Telemetry::Metrics::ProviderNNPtr metricsProvider;
    };

    Provider(const ProviderOpts& opts, const Opts& cpOpts);

    static QString name() { return "csp"; }

    DigestNNPtr getDigest() const override { return cpp::check_not_null(digest); }
    SignerNNPtr getSigner() const override { return cpp::check_not_null(signer); }
    CMSSignerNNPtr getCMSSigner() const override { return cpp::check_not_null(cmsSigner); }
    CertInfoFetcherNNPtr getCertInfoFetcher() const override { return cpp::assume_not_null(certInfoFetcher); }
    KeyContainersNNPtr getKeyContainers() const override { return cpp::check_not_null(keyContainers); }
    RemovableKeyContainersNNPtr getRemovableKeyContainers() const override
    {
        return cpp::check_not_null(removableKeyContainers);
    };

#ifdef USE_CRYPTOPRO_DSS
    CpDssNNPtr getCpDss() const override { return cpp::assume_not_null(cpDss); }
#endif

    void start() override;

private:
    DigestPtr digest;
    SignerPtr signer;
    CMSSignerPtr cmsSigner;
    CertInfoFetcherPtr certInfoFetcher;
    KeyContainersPtr keyContainers;
    RemovableKeyContainersPtr removableKeyContainers;
#ifdef USE_CRYPTOPRO_DSS
    CpDssPtr cpDss;
#endif
    std::shared_ptr<Impl::LicenseMetricsService> licenseMetricsService;
};
}
}

#pragma once

#include "../../cert_info_fetcher.h"
#include "config.h"

namespace Crypto {
namespace OpenSSL {
namespace Impl {

class CertInfoFetcher : public Crypto::CertInfoFetcher {
public:
    CertInfoFetcher(const ConfigPtr& config);
    virtual ~CertInfoFetcher() { }

    Info get(const QString& requestId, const QString& certAlias) const override;

private:
    ConfigPtr config;
};

}
}
}

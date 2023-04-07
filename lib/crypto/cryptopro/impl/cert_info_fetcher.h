#pragma once

#include "../../cert_info_fetcher.h"
#include "config.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class CertInfoFetcher : public Crypto::CertInfoFetcher {
public:
    CertInfoFetcher(const ConfigPtr& config);

    QByteArray getBody(const QString& certAlias) const override;

private:
    ConfigPtr config;
};

}
}
}

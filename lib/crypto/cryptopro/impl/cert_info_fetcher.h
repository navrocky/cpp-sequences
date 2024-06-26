#pragma once

#include <cpcsp/CSP_WinCrypt.h>

#include <lib/core/wrapper.h>

#include "../../cert_info_fetcher.h"
#include "config.h"
#include "definitions.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class CertInfoFetcher : public Crypto::CertInfoFetcher {
public:
    CertInfoFetcher(const ConfigPtr& config, const MutexPtr& m);

    Info get(const QString& requestId, const QString& certAlias) const override;

private:
    Wrapper<PCCERT_CONTEXT> getCertCtx(const QString& certAlias) const;

    ConfigPtr config;
    MutexPtr m;
};

}
}
}

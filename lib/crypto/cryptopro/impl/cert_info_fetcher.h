#pragma once

#include <cpcsp/CSP_WinCrypt.h>

#include <lib/core/required_ptr.h>
#include <lib/core/wrapper.h>

#include "../../cert_info_fetcher.h"
#include "definitions.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

class CertInfoFetcher : public Crypto::CertInfoFetcher {
public:
    struct Opts {
        RequiredPtr<Config> config;
        RequiredPtr<Mutex> m;
        RequiredPtr<CryptoContextProvider> cryptoContextProvider;
    };

    CertInfoFetcher(const Opts& opts);

    Info get(const ContextPtr& ctx, const QString& certAlias) const override;

private:
    Wrapper<PCCERT_CONTEXT> getCertCtx(const ContextPtr& ctx, const QString& certAlias) const;

    Opts opts;
};

}
}
}

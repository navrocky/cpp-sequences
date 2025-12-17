#pragma once

#include <cpcsp/CSP_WinCrypt.h>

#include <lib/core/required_ptr.h>
#include <lib/core/wrapper.h>

#include "../../cert_info_fetcher.h"
#include "definitions.h"

namespace Crypto {
namespace CryptoPro {
namespace Impl {

/// Получение информация о сертификате с использованием КриптоПРО CSP
class CertInfoFetcher : public Crypto::CertInfoFetcher {
public:
    struct Opts {
        ConfigNNPtr config;
        MutexNNPtr mutex;
        CryptoContextProviderNNPtr cryptoContextProvider;
    };

    CertInfoFetcher(const Opts& opts);

    Info get(const ContextPtr& ctx, const QString& certAlias) const override;
    Info getByData(const ContextPtr& ctx, const QByteArray& cert) const override;

private:
    Opts opts;
};
}
}
}

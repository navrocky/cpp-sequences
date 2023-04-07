#include "provider.h"

#include "impl/config.h"
#include "impl/digest.h"
#include "impl/signer.h"
#include "impl/cms_signer.h"
#include "impl/cert_info_fetcher.h"

namespace Crypto {
namespace CryptoPro {

Provider::Provider(const Core::Config& config)
{
    auto parsedConf = std::make_shared<Impl::Config>(config);
    digest = std::make_shared<Impl::Digest>();
    signer = std::make_shared<Impl::Signer>(parsedConf);
    cmsSigner = std::make_shared<Impl::CMSSigner>(parsedConf);
    certInfoFetcher = std::make_shared<Impl::CertInfoFetcher>(parsedConf);
}

}
}

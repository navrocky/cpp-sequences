#include "provider.h"

#include <lib/core/exception.h>

#include "impl/cert_info_fetcher.h"
#include "impl/cms_signer.h"
#include "impl/config.h"
#include "impl/digest.h"
#include "impl/signer.h"

namespace Crypto {
namespace CryptoPro {

Provider::Provider(const Core::ConfigNode& config)
{
    auto parsedConf = std::make_shared<Impl::Config>(config);
    digest = std::make_shared<Impl::Digest>();
    signer = std::make_shared<Impl::Signer>(parsedConf);
    cmsSigner = std::make_shared<Impl::CMSSigner>(parsedConf);
    certInfoFetcher = std::make_shared<Impl::CertInfoFetcher>(parsedConf);
}

KeyContainersPtr Provider::getKeyContainers() const { throw Core::TODOException("<b2dbc983>"); }

}
}

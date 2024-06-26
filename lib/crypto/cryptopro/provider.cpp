#include "provider.h"

#include "impl/cert_info_fetcher.h"
#include "impl/cms_signer.h"
#include "impl/config.h"
#include "impl/digest.h"
#include "impl/mutex.h"
#include "impl/signer.h"

namespace Crypto {
namespace CryptoPro {

Provider::Provider(const Core::ConfigNode& config)
{
    auto parsedConf = std::make_shared<Impl::Config>(config);
    auto m = std::make_shared<Impl::Mutex>(parsedConf->disableParallelQueries);

    digest = std::make_shared<Impl::Digest>(m);
    signer = std::make_shared<Impl::Signer>(parsedConf, m);
    cmsSigner = std::make_shared<Impl::CMSSigner>(parsedConf, m);
    certInfoFetcher = std::make_shared<Impl::CertInfoFetcher>(parsedConf, m);
}

}
}

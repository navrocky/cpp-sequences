#include "provider.h"

#include <lib/core/exception.h>

#include "impl/cert_info_fetcher.h"
#include "impl/cms_signer.h"
#include "impl/config.h"
#include "impl/digest.h"
#include "impl/key_containers.h"
#include "impl/key_containers_file_store.h"
#include "impl/mutex.h"
#include "impl/signer.h"

namespace Crypto {
namespace CryptoPro {

Provider::Provider(const ProviderOpts& opts)
{
    auto parsedConf = std::make_shared<Impl::Config>(opts.config);
    auto m = std::make_shared<Impl::Mutex>(parsedConf->disableParallelQueries);
    digest = std::make_shared<Impl::Digest>(m);
    signer = std::make_shared<Impl::Signer>(parsedConf, m);
    cmsSigner = std::make_shared<Impl::CMSSigner>(parsedConf, m);
    certInfoFetcher = std::make_shared<Impl::CertInfoFetcher>(parsedConf, m);

    auto store = std::make_shared<Impl::KeyContainersFileStore>(parsedConf->keyStoreDir);
    keyContainers = std::make_shared<Impl::KeyContainers>(store, parsedConf);
}

}
}

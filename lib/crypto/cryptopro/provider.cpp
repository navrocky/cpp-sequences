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
#include "impl/tools.h"

namespace Crypto {
namespace CryptoPro {

Provider::Provider(const ProviderOpts& opts)
{
    auto parsedConf = std::make_shared<Impl::Config>(opts.config);
    auto m = std::make_shared<Impl::Mutex>(parsedConf->disableParallelQueries);

    auto store = std::make_shared<Impl::KeyContainersFileStore>(parsedConf->keyStoreDir);

    auto cryptoContextProvider = std::make_shared<Impl::CryptoContextProvider>(Impl::CryptoContextProvider::Opts {
        .config = parsedConf,
        .keyContainerProvider = opts.keyContainerProvider,
        .store = store,
    });

    digest = std::make_shared<Impl::Digest>(m);
    signer = std::make_shared<Impl::Signer>(Impl::Signer::Opts {
        .config = parsedConf,
        .m = m,
        .cryptoContextProvider = cryptoContextProvider,
    });
    cmsSigner = std::make_shared<Impl::CMSSigner>(Impl::CMSSigner::Opts {
        .config = parsedConf,
        .m = m,
        .cryptoContextProvider = cryptoContextProvider,
    });
    certInfoFetcher = std::make_shared<Impl::CertInfoFetcher>(Impl::CertInfoFetcher::Opts {
        .config = parsedConf,
        .m = m,
        .cryptoContextProvider = cryptoContextProvider,
    });

    keyContainers = std::make_shared<Impl::KeyContainers>(Impl::KeyContainers::Opts {
        .mutex = m,
        .store = store,
        .cryptoContextProvider = cryptoContextProvider,
    });
}

}
}

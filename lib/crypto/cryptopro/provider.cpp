#include "provider.h"

#include <QLoggingCategory>

#include <lib/core/exception.h>
#include <lib/core/logger.h>

#include "impl/cert_info_fetcher.h"
#include "impl/cms_signer.h"
#include "impl/config.h"
#include "impl/crypto_context_provider.h"
#include "impl/digest.h"
#include "impl/dss_slave_client.h"
#include "impl/key_containers.h"
#include "impl/key_containers_file_store.h"
#include "impl/license_metrics_service.h"
#include "impl/mutex.h"
#include "impl/removable_key_containers.h"
#include "impl/signer.h"
#include "impl/tools.h"

#ifdef USE_CRYPTOPRO_DSS
#include "impl/cp_dss.h"
#endif

using namespace std;

CLASS_LOGGER(Crypto::CryptoPro::Provider)

namespace Crypto {
namespace CryptoPro {

Provider::Provider(const ProviderOpts& opts, const Opts& cpOpts)
{
    auto parsedConf = makeNNShared<Impl::Config>(opts.config);

    Core::logInit(log, "<7be2c6b3>",
        {
            LOG_VAR(parsedConf->keyStore),
            LOG_VAR(parsedConf->keyStoreDir),
            LOG_VAR(parsedConf->disableParallelQueries),
            LOG_VAR(parsedConf->useContextCache),
            LOG_VAR(parsedConf->checkRemovableIntervalMsec),
#ifdef USE_CRYPTOPRO_DSS
            LOG_VAR(parsedConf->dssSlaveBinaryPath),
#endif
        });

    auto mutex = makeNNShared<Impl::Mutex>(parsedConf->disableParallelQueries);

    auto store = makeNNShared<Impl::KeyContainersFileStore>(parsedConf->keyStoreDir);

    removableKeyContainers = make_shared<Impl::RemovableKeyContainers>(Impl::RemovableKeyContainers::Opts {
        .checkRemovableIntervalMsec = parsedConf->checkRemovableIntervalMsec,
    });

    auto cryptoContextProvider = makeNNShared<Impl::CryptoContextProvider>(Impl::CryptoContextProvider::Opts {
        .config = parsedConf.as_nullable(),
        .keyContainerProvider = opts.keyContainerProvider,
        .store = store,
        .removableKeyContainers = removableKeyContainers,
    });

    digest = make_shared<Impl::Digest>(Impl::Digest::Opts {
        .mutex = mutex,
    });

    signer = make_shared<Impl::Signer>(Impl::Signer::Opts {
        .config = parsedConf.as_nullable(),
        .mutex = mutex,
        .cryptoContextProvider = cryptoContextProvider,
    });
    cmsSigner = make_shared<Impl::CMSSigner>(Impl::CMSSigner::Opts {
        .mutex = mutex,
        .cryptoContextProvider = cryptoContextProvider,
        .config = parsedConf,
    });
    certInfoFetcher = make_shared<Impl::CertInfoFetcher>(Impl::CertInfoFetcher::Opts {
        .config = parsedConf,
        .mutex = mutex,
        .cryptoContextProvider = cryptoContextProvider,
    });

    keyContainers = make_shared<Impl::KeyContainers>(Impl::KeyContainers::Opts {
        .mutex = mutex,
        .store = store,
        .cryptoContextProvider = cryptoContextProvider,
    });

#ifdef USE_CRYPTOPRO_DSS
    cpDss = make_shared<Impl::CpDss>(Impl::CpDss::Opts {
        .cryptoContextProvider = cryptoContextProvider,
        .dssSlaveClient = makeNNShared<Impl::DssSlaveClientImpl>(Impl::DssSlaveClientImpl::Opts {
            .binaryPath = parsedConf->dssSlaveBinaryPath,
            .logLevel = parsedConf->dssSlaveLogLevel,
        }),
        .removableKeyContainers = removableKeyContainers,
    });
#endif

    licenseMetricsService = makeShared<Impl::LicenseMetricsService>(Impl::LicenseMetricsService::Opts {
        .checkIntervalSecs = parsedConf->checkLicenseIntervalSec,
        .metricsProvider = cpOpts.metricsProvider,
    });
}

void Provider::start() { static_pointer_cast<Impl::RemovableKeyContainers>(removableKeyContainers)->start(); }

}
}

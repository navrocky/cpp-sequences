#include "provider.h"

#include <QLoggingCategory>

#include <lib/core/exception.h>
#include <lib/core/logger.h>

#include "impl/cert_info_fetcher.h"
#include "impl/certificate_validator.h"
#include "impl/cms_signer.h"
#include "impl/config.h"
#include "impl/crypto_context_provider.h"
#include "impl/digest.h"
#include "impl/key_containers.h"
#include "impl/key_containers_file_store.h"
#include "impl/mutex.h"
#include "impl/removable_key_containers.h"
#include "impl/signer.h"
#include "impl/tools.h"

using namespace std;

namespace Crypto {
namespace CryptoPro {
namespace {
Q_LOGGING_CATEGORY(log, "Crypto::CryptoPro::Provider")
}

Provider::Provider(const ProviderOpts& opts)
{
    auto parsedConf = makeNNShared<Impl::Config>(opts.config);

    Core::logInit(log, "<7be2c6b3>",
        {
            LOG_VAR(parsedConf->keyStore),
            LOG_VAR(parsedConf->keyStoreDir),
            LOG_VAR(parsedConf->disableParallelQueries),
            LOG_VAR(parsedConf->useContextCache),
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

    Impl::CertificateValidator::Validators validators = { Impl::checkCertificateValidityPeriod };
    if (parsedConf->validateCertChain) {
        qCDebug(log) << "<75db2c41> Enable certificate chain validation";
        validators.push_back(Impl::verifyCertificateChain);
    }

    auto certValidator = makeNNShared<Impl::CertificateValidator>(std::move(validators));

    signer = make_shared<Impl::Signer>(Impl::Signer::Opts {
        .config = parsedConf.as_nullable(),
        .mutex = mutex,
        .cryptoContextProvider = cryptoContextProvider,
        .certificateValidator = certValidator.as_nullable(),
    });
    cmsSigner = make_shared<Impl::CMSSigner>(Impl::CMSSigner::Opts {
        .mutex = mutex,
        .cryptoContextProvider = cryptoContextProvider,
        .certificateValidator = certValidator,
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
}

void Provider::start() { static_pointer_cast<Impl::RemovableKeyContainers>(removableKeyContainers)->start(); }

}
}
